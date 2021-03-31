#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace {
struct Settings {
	int scaleExp = -1;
	bool initialized = false;
};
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

void zero_pad(App &app, vk::CommandBuffer &cmd, Image &inImg, Image &outImg)
{
	auto &experiment = app.experiments[app.experimentMap["zero_padding"]];
	auto &settings = cast<Settings>(experiment.settings[0]);
	auto outputBarrier          = Image::getMemoryBarrier(outImg.image, 1);
	outputBarrier.oldLayout     = vk::ImageLayout::eGeneral;
	outputBarrier.newLayout     = vk::ImageLayout::eTransferDstOptimal;
	outputBarrier.srcAccessMask = vk::AccessFlagBits::eMemoryWrite;
	outputBarrier.dstAccessMask = vk::AccessFlagBits::eTransferWrite;

	Image::memoryBarrier(cmd,
	                     outputBarrier,
	                     vk::PipelineStageFlagBits::eTransfer,
	                     vk::PipelineStageFlagBits::eTransfer);

	vk::ImageSubresourceRange imgRange(vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1);
	vk::ClearColorValue clearValue;
	clearValue.setFloat32({0.f, 0.f, 0.f, 0.f});
	cmd.clearColorImage(outImg.image, outImg.layout, clearValue, {imgRange});

	outputBarrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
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
	blit.srcSubresource.layerCount = 1;
	blit.dstSubresource.layerCount = 1;

	blit.srcOffsets[1] =
	    vk::Offset3D{int32_t(inImg.width), int32_t(inImg.height), 1};
	blit.srcSubresource.aspectMask = vk::ImageAspectFlagBits::eColor;

	float scale        = pow(2, settings.scaleExp);
	blit.dstOffsets[1] = vk::Offset3D{
	    int32_t(inImg.width * scale), int32_t(inImg.height * scale), 1};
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

void init_zero_padding_rp(App &               app,
                          RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          uint32_t            rpIdx)
{
	auto &      rpNode   = graph.renderPassNodes[rpIdx];
	const auto &pNode    = graph.pipelineNodes[rpNode.pipelines[0]];
	const auto &descNode = graph.descriptorSetNodes[pNode.descriptorSets[0]];
	const auto &inImgNode =
	    graph.imageNodes[descNode.imageViewMeta[descNode.descriptors[0].idx]
	                         .imageIdx];
	const auto &outImgNode =
	    graph.imageNodes[descNode.imageViewMeta[descNode.descriptors[1].idx]
	                         .imageIdx];
	auto &pass = renderer.passes[rpIdx];
	renderer.ctx.dev.waitIdle();
	for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
		auto &inImg = graph.imageStore[inImgNode.idx[i]];
		auto &outImg = graph.imageStore[outImgNode.idx[i]];
		auto  cmd      = pass.beginSubCommandBuffer(i);
		rpNode.preTransitions(&graph, &renderer, i);
		zero_pad(app, cmd, inImg, outImg);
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
	auto &experiment = app.experiments[app.experimentMap["zero_padding"]];
	experiment.settings.add(Settings{});
	auto &settings = cast<Settings>(experiment.settings.last());

	for (uint32_t i = 0; i < graph.renderPassNodes.size(); ++i) {
		auto &rpNode = graph.renderPassNodes[i];
		if (rpNode.name.endsWith("zero_pad")) { rpNode.customDraw = true; }
	}
	// app.gui_callbacks.push_back(
	//     {[&app]() {
	// 	     if (ImGui::CollapsingHeader("Zero Padding")) {
	// 		     ImGui::PushID("zero_padding");
	// 		     auto &experiment =
	// 		         app.experiments[app.experimentMap["zero_padding"]];
	// 		     auto &settings = cast<Settings>(experiment.settings.last());
	// 		     if (ImGui::DragInt(
	// 		             "Factor (2^N)", &settings.scaleExp, 1, -10, -1)) {
	// 			     app.reset            = true;
	// 			     settings.initialized = false;
	// 		     }
	// 		     ImGui::PopID();
	// 	     }
	// 	     return false;
	//      },
	//      GuiCallbackType::PROPERTIES});
	graph_ = &graph;
}


void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	auto &experiment = app.experiments[app.experimentMap["zero_padding"]];
	auto &settings = cast<Settings>(experiment.settings.last());

	if (!settings.initialized) {
		settings.initialized = true;
		for (uint32_t i = 0; i < graph.renderPassNodes.size(); ++i) {
			const auto &rpNode = graph.renderPassNodes[i];
			if (rpNode.name.endsWith("zero_pad")) {
				init_zero_padding_rp(app, graph, renderer, i);
			}
		}
	}
}
}
