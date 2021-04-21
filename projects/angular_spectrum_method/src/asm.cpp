#include "renderer.h"
#include "rendergraph_parser.h"

#include "scene_config.h"
#include "scene_config_parser.h"
#include <fstream>
#include <filesystem>

#include "cdf_computation.h"

namespace {
struct GPUSettings
{
	float dist          = 0.f;
	float aperture_size = 1.f;
	float lambda        = .65f;
	float lowpass       = 1024;
} gpuSettings;

struct Settings
{
	int max_steps = 0;
} settings;

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx)
{
	if (ImGui::Begin("Properties")) {
		if (ImGui::CollapsingHeader("settings")) {
			app.reset |= ImGui::DragFloat("distance", &gpuSettings.dist, 0.01f);
			app.reset |= ImGui::DragFloat(
			    "aperture_size", &gpuSettings.aperture_size, 0.01f);
			app.reset |= ImGui::DragFloat(
			    "lambda", &gpuSettings.lambda, 0.01f, 0.2f, .8f);
			app.reset |=
			    ImGui::SliderInt("maxSteps", &settings.max_steps, 0, 16);
			app.reset |= ImGui::DragFloat(
			    "lowpass", &gpuSettings.lowpass, 1.f, 1.0f, 1024.f);
		}
	}
	ImGui::End();

	{
		auto &settingsBuffer = graph.getBufferNode("settings");
		BufferMapper mapper(settingsBuffer.buffers[idx]);
		std::memcpy(mapper.data, &gpuSettings, sizeof(gpuSettings));
	}
	auto s = app.commonGPUState.s;
	bool enabled_changed =
	    RenderGraph::enable_renderpass(graph, renderer, "init/rp", s == 0);
	enabled_changed |= RenderGraph::enable_renderpass(
	    graph, renderer, "update/rp", s > 0 && s < settings.max_steps);

	for (const char *name : {"propagation/rp",
	                         "copy_in/fft_in/rp",
	                         "copy_out/fft_out/rp",
	                         // "upscale/upscale",
	                         // "zero_padding/zero_pad",
	                         "ifft_test/fft_pass",
	                         // "lowpass/rp",
	                         "fft_test/fft_pass"}) {
		enabled_changed |= RenderGraph::enable_renderpass(
		    graph, renderer, name, s < settings.max_steps);
	}



	if (enabled_changed) {
		// TODO too lazy to find the renderpasses i actually need to re
		// record, so just re record everything. For each image that is
		// used in this renderpass the set of transitions in the previous
		// and next renderpass have potentially changed
		for (int i = 0; i < graph.renderPassNodes.size(); ++i) {
			auto &pass = renderer.passes[i];
			pass.commandBuffers[idx].reset();
		}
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
		auto &settingsBuffer = graph.getBufferNode("settings");
		settingsBuffer.size = sizeof(gpuSettings);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	update(app, graph, renderer, idx);
}
}
