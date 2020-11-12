#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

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

struct ZeroPadSettings
{
	bool initialized = false;
	int  scaleFactor = 2;
} settings;

void zero_pad(Renderer &         renderer,
              Image &            imgInput,
              Image &            imgOutput,
              vk::CommandBuffer &cmd,
              int                factor,
              vk::Filter         filter = vk::Filter::eLinear)
{
	vk::ImageSubresourceRange imgRange(vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1);
	vk::ClearColorValue clearValue;
	clearValue.setFloat32({0.f, 0.f, 0.f, 0.f});
	cmd.clearColorImage(imgOutput.image, imgOutput.layout, clearValue, {imgRange});

	auto outputBarrier          = Image::getMemoryBarrier(imgOutput.image, 1);
	outputBarrier.oldLayout     = vk::ImageLayout::eGeneral;
	outputBarrier.newLayout     = vk::ImageLayout::eTransferDstOptimal;
	outputBarrier.srcAccessMask = vk::AccessFlagBits::eMemoryWrite;
	outputBarrier.dstAccessMask = vk::AccessFlagBits::eTransferWrite;

	Image::memoryBarrier(cmd,
	                     outputBarrier,
	                     vk::PipelineStageFlagBits::eTransfer,
	                     vk::PipelineStageFlagBits::eTransfer);

	auto inputBarrier          = Image::getMemoryBarrier(imgInput.image, 1);
	inputBarrier.oldLayout     = vk::ImageLayout::eGeneral;
	inputBarrier.newLayout     = vk::ImageLayout::eTransferSrcOptimal;
	inputBarrier.srcAccessMask = vk::AccessFlagBits::eMemoryRead;
	inputBarrier.dstAccessMask = vk::AccessFlagBits::eTransferRead;
	Image::memoryBarrier(cmd,
	                     inputBarrier,
	                     vk::PipelineStageFlagBits::eTransfer,
	                     vk::PipelineStageFlagBits::eTransfer);

	vk::ImageBlit blit;
	blit.srcSubresource.mipLevel       = 0;
	blit.srcSubresource.baseArrayLayer = 0;
	blit.srcSubresource.layerCount     = 1;
	blit.srcOffsets[0]                 = vk::Offset3D{0, 0, 0};
	blit.srcOffsets[1] =
	    vk::Offset3D{int32_t(imgInput.width), int32_t(imgInput.height), 1};
	blit.srcSubresource.aspectMask = vk::ImageAspectFlagBits::eColor;

	blit.dstSubresource.mipLevel       = 0;
	blit.dstSubresource.baseArrayLayer = 0;
	blit.dstSubresource.layerCount     = 1;
	blit.dstOffsets[0]                 = vk::Offset3D{0, 0, 0};
	blit.dstOffsets[1] = vk::Offset3D{std::max(int32_t(imgInput.width / factor), 1),
	                                  std::max(int32_t(imgInput.height / factor), 1),
	                                  1};
	blit.dstSubresource.aspectMask = vk::ImageAspectFlagBits::eColor;
	cmd.blitImage(imgInput.image,
	              vk::ImageLayout::eTransferSrcOptimal,
	              imgOutput.image,
	              vk::ImageLayout::eTransferDstOptimal,
	              {blit},
	              filter);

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

void init_zero_padding_rp(RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          uint32_t            rpIdx)
{
	auto &      rpNode   = graph.renderPassNodes[rpIdx];
	const auto &pNode    = graph.pipelineNodes[rpNode.pipelines[0]];
	const auto &descNode = graph.descriptorSetNodes[pNode.descriptorSets[0]];
	const auto &imgInputNode =
	    graph.imageNodes[descNode.imageViewMeta[descNode.descriptors[0].idx]
	                         .imageIdx];
	const auto &imgOutputNode =
	    graph.imageNodes[descNode.imageViewMeta[descNode.descriptors[1].idx]
	                         .imageIdx];
	auto &pass = renderer.passes[rpIdx];
	renderer.ctx.dev.waitIdle();
	for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
		auto &imgInput = graph.imageStore[imgInputNode.idx[i]];
		auto &imgOutput = graph.imageStore[imgOutputNode.idx[i]];
		auto  cmd      = pass.beginSubCommandBuffer(i);
		rpNode.preTransitions(&graph, &renderer, i);
		zero_pad(renderer, imgInput, imgOutput, cmd, settings.scaleFactor);
		rpNode.postTransitions(&graph, &renderer, i);
		cmd.end();
	}
}

RenderGraph::Graph *graph_ = nullptr;

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
	for (uint32_t i = 0; i < graph.renderPassNodes.size(); ++i) {
		auto &rpNode = graph.renderPassNodes[i];
		if (rpNode.name.endsWith("zero_pad")) { rpNode.customDraw = true; }
	}
	app.gui_callbacks.push_back(
	  {[&app]() {
		    if (ImGui::CollapsingHeader("Zero Padding")) {
			    ImGui::PushID("zero_padding");
					if (ImGui::DragInt(
						"Factor (1/N)", &settings.scaleFactor, 2, 2, 16)) {
						app.reset = true;
						settings.initialized = false;
					}
			    ImGui::PopID();
		    }
		    return false;
	    },
	    GuiCallbackType::PROPERTIES});
	graph_ = &graph;
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	if (!settings.initialized) {
		settings.initialized = true;
		for (uint32_t i = 0; i < graph.renderPassNodes.size(); ++i) {
			const auto &rpNode = graph.renderPassNodes[i];
			if (rpNode.name.endsWith("zero_pad")) {
				init_zero_padding_rp(graph, renderer, i);
			}
		}
	}
}
}
