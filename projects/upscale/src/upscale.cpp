#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct
{
	int scale;
} settings;
}  // namespace

void upscale(vk::CommandBuffer cmd, Image &inImg, Image &outImg)
{
	auto outputBarrier          = Image::getMemoryBarrier(outImg.image, 1);
	outputBarrier.oldLayout     = vk::ImageLayout::eGeneral;
	outputBarrier.newLayout     = vk::ImageLayout::eTransferDstOptimal;
	outputBarrier.srcAccessMask = vk::AccessFlagBits::eMemoryWrite;
	outputBarrier.dstAccessMask = vk::AccessFlagBits::eTransferWrite;

	Image::memoryBarrier(cmd,
	                     outputBarrier,
	                     vk::PipelineStageFlagBits::eTransfer,
	                     vk::PipelineStageFlagBits::eTransfer);

	auto inputBarrier          = Image::getMemoryBarrier(inImg.image, 1);
	inputBarrier.oldLayout     = vk::ImageLayout::eGeneral;
	inputBarrier.newLayout     = vk::ImageLayout::eTransferSrcOptimal;
	inputBarrier.srcAccessMask = vk::AccessFlagBits::eMemoryRead;
	inputBarrier.dstAccessMask = vk::AccessFlagBits::eTransferRead;
	Image::memoryBarrier(cmd,
	                     inputBarrier,
	                     vk::PipelineStageFlagBits::eTransfer,
	                     vk::PipelineStageFlagBits::eTransfer);

	vk::ImageBlit blit;
	blit.srcSubresource.layerCount     = 1;
	blit.srcOffsets[1] =
	    vk::Offset3D{int32_t(inImg.width / 2), int32_t(inImg.height / 2), 1};
	blit.srcSubresource.aspectMask = vk::ImageAspectFlagBits::eColor;

	blit.dstSubresource.layerCount     = 1;
	blit.dstOffsets[1]                 = vk::Offset3D{
        std::max(int32_t(outImg.width), 1),
        std::max(int32_t(outImg.height), 1),
        1};
	blit.dstSubresource.aspectMask = vk::ImageAspectFlagBits::eColor;
	cmd.blitImage(inImg.image,
	              vk::ImageLayout::eTransferSrcOptimal,
	              outImg.image,
	              vk::ImageLayout::eTransferDstOptimal,
	              {blit},
				  vk::Filter::eLinear);

	inputBarrier.oldLayout = vk::ImageLayout::eTransferSrcOptimal;
	inputBarrier.newLayout = vk::ImageLayout::eGeneral;
	Image::memoryBarrier(cmd,
	                     inputBarrier,
	                     vk::PipelineStageFlagBits::eAllCommands,
	                     vk::PipelineStageFlagBits::eAllCommands);
	outputBarrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
	outputBarrier.newLayout = vk::ImageLayout::eGeneral;
	Image::memoryBarrier(cmd,
	                     outputBarrier,
	                     vk::PipelineStageFlagBits::eAllCommands,
	                     vk::PipelineStageFlagBits::eAllCommands);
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
		auto &rpNode = graph.renderPassNodes[i];
		if (rpNode.name.endsWith("upscale")) {
			rpNode.customDraw = true;
			break;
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

		uint32_t rpNodeIdx = 0;
		for (; rpNodeIdx < graph.renderPassNodes.size(); ++rpNodeIdx) {
			if (graph.renderPassNodes[rpNodeIdx].name.endsWith("upscale"))
				break;
		}

		auto &rpNode   = graph.renderPassNodes[rpNodeIdx];
		auto &pipeNode = graph.pipelineNodes[rpNode.pipelines[0]];
		auto &descNode = graph.descriptorSetNodes[pipeNode.descriptorSets[0]];

		auto &inImgNode =
		    graph.imageNodes[descNode.imageViewMeta[descNode.descriptors[0].idx]
		                         .imageIdx];
		auto &outImgNode =
		    graph.imageNodes[descNode.imageViewMeta[descNode.descriptors[1].idx]
		                         .imageIdx];

		auto &pass = renderer.passes[rpNodeIdx];
		renderer.ctx.dev.waitIdle();
		for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
			auto cmd = pass.beginSubCommandBuffer(i);
			rpNode.preTransitions(&graph, &renderer, i);
			auto &pipelineNode = graph.pipelineNodes[rpNode.pipelines[0]];
			auto &inImg  = graph.imageStore[inImgNode.idx[i]];
			auto &outImg = graph.imageStore[outImgNode.idx[i]];
			upscale(cmd, inImg, outImg);
			rpNode.postTransitions(&graph, &renderer, i);
			cmd.end();
		}
	}
}
}
