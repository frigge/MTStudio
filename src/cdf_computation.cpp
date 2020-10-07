#include "rendergraph.h"
#include "defer.h"
#include "scene_config.h"
#include "scene_config_parser.h"

#include "cdf_computation.h"

void copy_image(vk::CommandBuffer cmd,
                vk::Image &       src,
                vk::Image &       dst,
                uint32_t          width,
                uint32_t          height,
                vk::ImageLayout   oldLayout,
                vk::ImageLayout   newLayout)
{
	using StageFlags  = vk::PipelineStageFlagBits;
	using AccessFlags = vk::AccessFlagBits;

	if (newLayout == vk::ImageLayout::eUndefined)
		newLayout = oldLayout;

	auto srcBarrier = Image::getMemoryBarrier(src, 1);
	srcBarrier.setSrcAccessMask(AccessFlags::eShaderWrite)
	    .setDstAccessMask(AccessFlags::eTransferRead)
	    .setOldLayout(oldLayout)
	    .setNewLayout(vk::ImageLayout::eTransferSrcOptimal);

	cmd.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands,
	                    StageFlags::eTransfer,
	                    {},
	                    {},
	                    {},
	                    {srcBarrier});

	auto dstBarrier = Image::getMemoryBarrier(dst, 1);
	dstBarrier.setDstAccessMask(AccessFlags::eTransferWrite)
	    .setOldLayout(vk::ImageLayout::eUndefined)
	    .setNewLayout(vk::ImageLayout::eTransferDstOptimal);

	cmd.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands,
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
	                    vk::PipelineStageFlagBits::eAllCommands,
	                    {},
	                    {},
	                    {},
	                    {dstBarrier});
}

void compute_cdf_2d(RenderGraph::Graph &    graph,
                    Renderer &              renderer,
                    RenderGraph::ImageNode &srcImageNode,
                    RenderGraph::ImageNode &dstImageNode,
                    RenderGraph::ImageNode &tmpImageNode,
                    const char *            cdf_module_path)
{
	for (uint32_t idx = 0; idx < renderer.MAX_FRAMES_IN_FLIGHT; ++idx) {
		auto & srcImage = graph.imageStore[srcImageNode.idx[idx]];
		auto & dstImage = graph.imageStore[dstImageNode.idx[idx]];
		auto & tmpImage = graph.imageStore[tmpImageNode.idx[idx]];
		String str;

		{
			str.format("%s/cdf_u/pipe", cdf_module_path);
			auto &cdfPipelineNode = graph.getPipelineNode(str.begin());
			str.format("%s/cdf_u/rp", cdf_module_path);
			auto &cdfRenderPassNode = graph.getRenderPassNode(str.begin());
			auto &cdfRenderPass =
			    renderer.passes[graph.renderPassNodeMap[str.begin()]];
			cdfRenderPassNode.customDraw =
			    [](RenderGraph::Graph *, Renderer *, uint32_t) {};
			auto     cmd = cdfRenderPass.beginSubCommandBuffer(idx);
			Deferred destroy_cmd([&cmd]() { cmd.end(); });

			cdfRenderPassNode.preTransitions(&graph, &renderer, idx);

			uint32_t threadCnt = srcImage.width * (srcImage.height + 1) + 64;
			auto &   pipeline  = renderer.computePipelines[cdfPipelineNode.idx];
			pipeline.bind(cmd);
			cdfPipelineNode.bindDescriptorSets(&graph, &renderer, idx, cmd);

			copy_image(cmd,
			           srcImage.image,
			           dstImage.image,
			           srcImage.width,
			           srcImage.height,
			           vk::ImageLayout::eGeneral);
			for (uint32_t i = 0; i < ceil(log2(double(srcImage.width))); ++i) {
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
			str.format("%s/cdf_v/pipe", cdf_module_path);
			auto &cdfPipelineNode = graph.getPipelineNode(str.begin());
			str.format("%s/cdf_v/rp", cdf_module_path);
			auto &cdfRenderPassNode = graph.getRenderPassNode(str.begin());
			auto &cdfRenderPass =
			    renderer.passes[graph.renderPassNodeMap[str.begin()]];
			cdfRenderPassNode.customDraw =
			    [](RenderGraph::Graph *, Renderer *, uint32_t) {};

			auto cmd =
			    cdfRenderPass.beginSubCommandBuffer(idx);
			Deferred destroy_cmd([&cmd]() { cmd.end(); });

			uint32_t threadCnt = srcImage.width + 64;
			auto &   pipeline  = renderer.computePipelines[cdfPipelineNode.idx];
			pipeline.bind(cmd);
			cdfPipelineNode.bindDescriptorSets(&graph, &renderer, 0, cmd);

			for (uint32_t i = 0; i < ceil(log2(double(srcImage.height))); ++i) {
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
			cdfRenderPassNode.postTransitions(&graph, &renderer, idx);
		}
	}
}

void enable_cdf_computation(RenderGraph::Graph &graph,
                            Renderer &          renderer,
                            const char *        cdf_module_path,
                            bool                enable)
{
	String rpname = String().format("%s/cdf_u/rp", cdf_module_path);
	renderer.passes[graph.renderPassNodeMap[rpname.begin()]].enabled = enable;
	rpname.format("%s/cdf_v/rp", cdf_module_path);
	renderer.passes[graph.renderPassNodeMap[rpname.begin()]].enabled = enable;
}
