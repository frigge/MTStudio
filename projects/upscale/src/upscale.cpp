#include "glm_include.h"
#include "rendergraph.h"

#include "rect.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct Settings
{
	int  scaleExp    = 1;
	bool initialized = false;
} settings;
}  // namespace

void upscale(App &app, vk::CommandBuffer cmd, Image &inImg, Image &outImg)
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

	vk::ImageSubresourceRange imgRange(vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1);
	vk::ClearColorValue clearValue;
	clearValue.setFloat32({0.f, 0.f, 0.f, 0.f});
	cmd.clearColorImage(outImg.image, outImg.layout, clearValue, {imgRange});
	outputBarrier.oldLayout = outputBarrier.newLayout;
	Image::memoryBarrier(cmd,
	                     outputBarrier,
	                     vk::PipelineStageFlagBits::eTransfer,
	                     vk::PipelineStageFlagBits::eTransfer);

	vk::ImageBlit blit;
	blit.srcSubresource.layerCount = 1;
	blit.dstSubresource.layerCount = 1;
	blit.srcSubresource.aspectMask = vk::ImageAspectFlagBits::eColor;
	blit.dstSubresource.aspectMask = vk::ImageAspectFlagBits::eColor;

	float scale = pow(2, settings.scaleExp);
	Rect srcRect{Vec2f(0), Vec2f(inImg.width * scale, inImg.height * scale)};

	blit.srcOffsets[1] = vk::Offset3D{int(srcRect.br.x), int(srcRect.br.y), 1};
	Rect dstRect = srcRect;
	dstRect += Rect{Vec2f(0), Vec2f(outImg.width, outImg.height)}.center() - dstRect.center();

	blit.dstOffsets[0] = vk::Offset3D{int(dstRect.tl.x), int(dstRect.tl.y), 1};
	blit.dstOffsets[1] = vk::Offset3D{int(dstRect.br.x), int(dstRect.br.y), 1};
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
}

App *app_ = nullptr;

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
    static bool initialized = false;
    if(!initialized) {
        initialized = true;

        auto &experiment = app.experiments[app.experimentMap["pipelines"]];
        auto &rpInitialized = cast<Array<bool>>(experiment.settings[0]);
        for (int i = 0; i < graph.renderPassNodes.size(); ++i) {
            auto &rpNode = graph.renderPassNodes[i];
            if (rpNode.name.endsWith("upscale")) {
                rpInitialized[i] = true;
                break;
            }
        }
    }

	ImGui::Begin("Properties");
	if (ImGui::CollapsingHeader("Upscale")) {
		if (app.experimentMap.contains("zero_padding")) {
			auto &experiment =
			    app.experiments[app.experimentMap["zero_padding"]];
			auto &zp_settings = cast<Settings>(experiment.settings[0]);
			ImGui::Text("Scale Power: %i", settings.scaleExp);
		} else {
			if (ImGui::DragInt(
			        "Factor (2^N)", &settings.scaleExp, 1, -10, -1)) {
				app.reset            = true;
				settings.initialized = false;
			}
		}
	}
	ImGui::End();

	if (app.experimentMap.contains("zero_padding")) {
		auto &experiment = app.experiments[app.experimentMap["zero_padding"]];
		auto &zp_settings = cast<Settings>(experiment.settings[0]);
		settings.initialized = settings.scaleExp == zp_settings.scaleExp;
		settings.scaleExp    = zp_settings.scaleExp;
	}
	if (!settings.initialized) {
		settings.initialized = true;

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
			upscale(app, cmd, inImg, outImg);
			rpNode.postTransitions(&graph, &renderer, i);
			cmd.end();
		}
	}
}
}
