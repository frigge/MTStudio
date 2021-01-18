#include "renderer.h"
#include "rendergraph_parser.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "glm/gtc/type_ptr.hpp"
#include "img_io.h"

#include "ImGuizmo.h"
#include "gui.h"

#ifdef WIN32
	#include <filesystem>
#else
	#include <experimental/filesystem>
#endif
#include <fstream>

#include "defer.h"
#include "cdf_computation.h"

#include "wave_optics.h"

namespace {
struct alignas(16) Aperture
{
	glm::vec4 right{1, 0, 0, 0.0};
	glm::vec4 up{0, 1, 0, 0.0};
	glm::vec4 normal{0, 0, 1, 0.0};
	glm::vec4 pos{0, 0, 0.4, 1.0};
	float     width{1.5};
	float     height{1.5};
	float     importance_sampling{1.f};
};

#define MAX_HOLOGRAM_POINTS 1024

struct alignas(16) ShaderSettings
{
	SpectralSettings spectral;
};

struct Settings
{
	ShaderSettings gpu;
	Aperture       gpu_aperture_settings;
	bool           symmetric_aperture{true};
} settings;
}

void spectral_gui(App &                    app,
                  Renderer &               renderer,
                  RenderGraph::BufferNode &lightBufferNode,
                  SpectralSettings &       spectral)
{
	if (lightBufferNode.buffers.empty()) {
		fprintf(stderr, "ERROR: spectral light buffer is not initialized\n");
		assert(false);
		exit(EXIT_FAILURE);
	}
	if (ImGui::CollapsingHeader("Spectral Light Settings")) {
		app.reset |= ImGui::SliderInt("phase_bins", &spectral.phase_bins, 1, 8);
		app.reset |= ImGui::DragInt(
		    "phase_samples", &spectral.phase_samples, 1.f, 0, 1 << 15);
		app.reset |= ImGui::DragFloat(
		    "phase_range", &spectral.phase_range, 0.1f, 0.0f, 2.f * PI);
		app.reset |= ImGui::DragInt(
		    "wave_magnitude", &spectral.wave_magnitude, 1, 0, 15);

		BufferMapper mapper(lightBufferNode.buffers[0]);
		auto *       lights = (SpectralLight *)mapper.data;

		auto &scene = app.scenes[app.active_scene];
		auto idx = scene.commonGPUState.current_selection;
		if (idx == ~0u) return;
		
		auto &obj = scene.objects[idx];
		if (obj.type == SceneObjectType::POINTLIGHT) {
			ImGui::Text("Light Idx: %i", obj.dataIdx);
			app.reset |=
			    ImGui::SliderFloat("wavelength_mean",
			                       &lights[obj.dataIdx].wavelength_mean,
			                       0.4f,
			                       0.7f);
			app.reset |=
			    ImGui::SliderFloat("wavelength_deviation",
			                       &lights[obj.dataIdx].wavelength_deviation,
			                       0.0f,
			                       0.3f);
			app.reset |= ImGui::SliderInt(
			    "wave_samples", &settings.gpu.spectral.wave_samples, 0, 64);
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
	static bool init = false;
	assert(!init);
	if (!init) {
		init = true;
	}

	auto &settingsNode = graph.getBufferNode("spectral_settings/waveoptic_settings");
	settingsNode.size += sizeof(ShaderSettings);

	auto &apertureSettingsNode = graph.getBufferNode("spectral_settings/aperture_settings");
	apertureSettingsNode.size += sizeof(Aperture);

	if (graph.bufferNodeMap.contains("spectral_settings/spectral_lights")) {
		auto &lightBufferNode =
		    graph.getBufferNode("spectral_settings/spectral_lights");
		lightBufferNode.size  = sizeof(SpectralLight) * MAX_LIGHTS;
		lightBufferNode.create(&graph, &renderer);
		//buffers might still be empty if lightBufferNode is not in use and thus has no usageflags
		//TODO might check that explicitly ...
		if (!lightBufferNode.buffers.empty()) {
			BufferMapper   mapper(lightBufferNode.buffers[0]);
			SpectralLight *data = (SpectralLight *)mapper.data;
			for (int i = 0; i < MAX_LIGHTS; ++i) { data[i] = SpectralLight(); }
		}
		app.gui_callbacks.push_back(
		    {[&renderer, &graph, &app, &lightBufferNode]() {
			     spectral_gui(
			         app, renderer, lightBufferNode, settings.gpu.spectral);
			     return false;
		     },
		     GuiCallbackType::PROPERTIES});
	}
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	auto &settingsNode = graph.getBufferNode("spectral_settings/waveoptic_settings");
	{
		BufferMapper mapper(settingsNode.buffers[idx]);
		std::memcpy(mapper.data, &settings, sizeof(ShaderSettings));
	}
}
}
