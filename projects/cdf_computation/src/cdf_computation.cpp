#include "rendergraph.h"
#include "defer.h"
#include "scene_config.h"
#include "scene_config_parser.h"

using namespace RenderGraph;

void copy_image(vk::CommandBuffer cmd,
                       vk::Image &       src,
                       vk::Image &       dst,
                       uint32_t          width,
                       uint32_t          height,
                       vk::ImageLayout   oldLayout,
                       vk::ImageLayout newLayout = vk::ImageLayout::eUndefined)
{
	using StageFlags  = vk::PipelineStageFlagBits;
	using AccessFlags = vk::AccessFlagBits;

	if (newLayout == vk::ImageLayout::eUndefined) newLayout = oldLayout;

	auto srcBarrier = Image::getMemoryBarrier(src, 1);
	srcBarrier.setSrcAccessMask(AccessFlags::eMemoryWrite)
	    .setDstAccessMask(AccessFlags::eTransferRead)
	    .setOldLayout(oldLayout)
	    .setNewLayout(vk::ImageLayout::eTransferSrcOptimal);

	cmd.pipelineBarrier(StageFlags::eAllCommands,
	                    StageFlags::eTransfer,
	                    {},
	                    {},
	                    {},
	                    {srcBarrier});

	auto dstBarrier = Image::getMemoryBarrier(dst, 1);
	dstBarrier
	    .setSrcAccessMask(AccessFlags::eMemoryWrite | AccessFlags::eMemoryRead)
	    .setDstAccessMask(AccessFlags::eTransferWrite)
	    .setOldLayout(vk::ImageLayout::eUndefined)
	    .setNewLayout(vk::ImageLayout::eTransferDstOptimal);

	cmd.pipelineBarrier(StageFlags::eAllCommands,
	                    StageFlags::eTransfer,
	                    {},
	                    {},
	                    {},
	                    {dstBarrier});

	vk::ImageCopy region;
	region.setExtent({width, height, 1});
	region.srcSubresource.setLayerCount(1).setAspectMask(
	    vk::ImageAspectFlagBits::eColor);
	region.dstSubresource.setLayerCount(1).setAspectMask(
	    vk::ImageAspectFlagBits::eColor);
	cmd.copyImage(src,
	              vk::ImageLayout::eTransferSrcOptimal,
	              dst,
	              vk::ImageLayout::eTransferDstOptimal,
	              1,
	              &region);

	srcBarrier.setOldLayout(vk::ImageLayout::eTransferSrcOptimal)
	    .setNewLayout(oldLayout)
	    .setSrcAccessMask(AccessFlags::eTransferWrite)
	    .setDstAccessMask(AccessFlags::eShaderRead);

	cmd.pipelineBarrier(StageFlags::eTransfer,
	                    StageFlags::eAllCommands,
	                    {},
	                    {},
	                    {},
	                    {srcBarrier});

	dstBarrier.setSrcAccessMask(AccessFlags::eTransferWrite)
	    .setDstAccessMask(AccessFlags::eShaderRead)
	    .setOldLayout(vk::ImageLayout::eTransferDstOptimal)
	    .setNewLayout(newLayout);

	cmd.pipelineBarrier(StageFlags::eTransfer,
	                    StageFlags::eAllCommands,
	                    {},
	                    {},
	                    {},
	                    {dstBarrier});
}

void compute_cdf_2d(Graph &graph, Renderer &renderer, uint32_t cdfVIdx)
{
	auto &   cdfvRenderPassNode = graph.renderPassNodes[cdfVIdx];
	uint32_t cdfUIdx            = cdfvRenderPassNode.dependencies[0];
	auto &   cdfuRenderPassNode = graph.renderPassNodes[cdfUIdx];

	auto &pipelineNode =
	    graph.pipelineNodes[cdfuRenderPassNode.pipelines[0]];
	const auto &descriptorSetNode =
	    graph.descriptorSetNodes[pipelineNode.descriptorSets[0]];
	uint32_t tmpIdx =
	    descriptorSetNode.imageViewMeta[descriptorSetNode.descriptors[1].idx]
	        .imageIdx;
	uint32_t dstIdx =
	    descriptorSetNode.imageViewMeta[descriptorSetNode.descriptors[2].idx]
	        .imageIdx;
	ImageNode &dstImageNode = graph.imageNodes[dstIdx];
	ImageNode &tmpImageNode = graph.imageNodes[tmpIdx];
	uint32_t threadCnt = dstImageNode.width * dstImageNode.height + 64;
	pipelineNode.compute_threads = threadCnt;

	for (uint32_t idx = 0; idx < renderer.MAX_FRAMES_IN_FLIGHT; ++idx) {
		auto & dstImage = graph.imageStore[dstImageNode.idx[idx]];
		auto & tmpImage = graph.imageStore[tmpImageNode.idx[idx]];
		String str;

		{
			auto &cdfPipelineNode =
			    graph.pipelineNodes[cdfuRenderPassNode.pipelines[0]];
			auto &cdfRenderPass = renderer.passes[cdfUIdx];
			auto     cmd = cdfRenderPass.beginSubCommandBuffer(idx);
			Deferred destroy_cmd([&cmd]() { cmd.end(); });

			cdfuRenderPassNode.preTransitions(&graph, &renderer, idx);

			auto &   pipeline  = renderer.computePipelines[cdfPipelineNode.idx];
			pipeline.bind(cmd);
			cdfPipelineNode.bindDescriptorSets(&graph, &renderer, idx, cmd);

			for (uint32_t i = 0; i < uint32_t(ceil(log2f(float(dstImage.width)))); ++i) {
				copy_image(cmd,
				           dstImage.image,
				           tmpImage.image,
				           dstImage.width,
				           dstImage.height,
				           vk::ImageLayout::eGeneral);
				cmd.pushConstants(*pipeline.pipelineLayout,
				                  vk::ShaderStageFlagBits::eCompute,
				                  0,
				                  sizeof(uint32_t),
				                  &i);
				cmd.dispatch(threadCnt / 64, 1, 1);
			}
		}
		{
			auto &cdfPipelineNode =
			    graph.pipelineNodes[cdfvRenderPassNode.pipelines[0]];

			uint32_t threadCnt = dstImage.width + 64;
			cdfPipelineNode.compute_threads = threadCnt;
			auto &cdfRenderPass = renderer.passes[cdfVIdx];
			auto     cmd = cdfRenderPass.beginSubCommandBuffer(idx);
			Deferred destroy_cmd([&cmd]() { cmd.end(); });

			auto &   pipeline  = renderer.computePipelines[cdfPipelineNode.idx];
			pipeline.bind(cmd);
			cdfPipelineNode.bindDescriptorSets(&graph, &renderer, 0, cmd);

			for (uint32_t i = 0; i < uint32_t(ceil(log2f(float(dstImage.width)))); ++i) {
				copy_image(cmd,
				           dstImage.image,
				           tmpImage.image,
				           dstImage.width,
				           dstImage.height,
				           vk::ImageLayout::eGeneral);
				cmd.pushConstants(*pipeline.pipelineLayout,
				                  vk::ShaderStageFlagBits::eCompute,
				                  0,
				                  sizeof(uint32_t),
				                  &i);
				cmd.dispatch(threadCnt / 64, 1, 1);
			}
			cdfvRenderPassNode.postTransitions(&graph, &renderer, idx);
		}
	}
}

void init_cdf_computation_commandbuffers(App &app, Graph &graph, Renderer &renderer)
{

	for (int i = 0; i < graph.renderPassNodes.size(); ++i) {
		if (graph.renderPassNodes[i].name.contains("cdf_v/rp")) {
			compute_cdf_2d(graph, renderer, i);
		}
	}
}

extern "C" {
void MT_DLL_EXPORT init(App &               app,
                        GLFWwindow *        window,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const SceneConfig & cfg);

void MT_DLL_EXPORT update(App &               app,
                          RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          uint32_t            idx,
                          float               delta);

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
	for (int i = 0; i < graph.renderPassNodes.size(); ++i) {
		if (graph.renderPassNodes[i].name.endsWith("cdf_v/rp")) {
			auto &   cdfvRenderPassNode = graph.renderPassNodes[i];
			uint32_t cdfUIdx            = cdfvRenderPassNode.dependencies[0];
			auto &   cdfuRenderPassNode = graph.renderPassNodes[cdfUIdx];

			auto &pipelineNode =
			    graph.pipelineNodes[cdfuRenderPassNode.pipelines[0]];
			const auto &descriptorSetNode =
			    graph.descriptorSetNodes[pipelineNode.descriptorSets[0]];
			uint32_t pdfIdx =
			    descriptorSetNode
			        .imageViewMeta[descriptorSetNode.descriptors[0].idx]
			        .imageIdx;
			uint32_t tmpIdx =
			    descriptorSetNode
			        .imageViewMeta[descriptorSetNode.descriptors[1].idx]
			        .imageIdx;
			uint32_t cdfIdx =
			    descriptorSetNode
			        .imageViewMeta[descriptorSetNode.descriptors[2].idx]
			        .imageIdx;
			ImageNode &pdfImageNode = graph.imageNodes[pdfIdx];
			ImageNode &cdfImageNode = graph.imageNodes[cdfIdx];
			ImageNode &tmpImageNode = graph.imageNodes[tmpIdx];

			cdfImageNode.width  = pdfImageNode.width;
			cdfImageNode.height = pdfImageNode.height + 1;
			tmpImageNode.width  = pdfImageNode.width;
			tmpImageNode.height = pdfImageNode.height + 1;
		}
	}
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	static bool initialized = false;
	if (!initialized) {
		initialized = true;
		init_cdf_computation_commandbuffers(app, graph, renderer);
	}
}
}
