#include "renderer.h"
#include "rendergraph_parser.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "ImGuizmo.h"
#include "gui.h"

#include "deferred_rendering.h"

#include "wave_optics.h"

namespace  {
enum ApertureType : int
{
	APERTURE_TYPE_RECTANGLE = 0,
	APERTURE_TYPE_ELIPSE    = 1
};

enum Method : int
{
	METHOD_MONTECARLO  = 0,
	METHOD_FRAUENHOFER = 1
};

struct alignas(16) ShaderSettings
{
	SpectralSettings spectral;
	int aperture_samples{1};
};

struct Settings
{
	ShaderSettings gpu;
	bool           cdf_cmd_buffers_initialized{false};
	int            current_method{METHOD_MONTECARLO};
	bool           hologram_mode{false};
	bool           capture_speckle{false};
} settings;

struct WaveOpticMaterial
{
	float scale;
	float height;
};
}

void create_and_init_surface_height(RenderGraph::Graph &graph,
                                    Renderer &          renderer)
{
	auto &assetNode = graph.getAssetNode("scene_geometry/scene");
	uint32_t objectCnt =
	    assetNode.objects.meshData.perObject.firstVertex.size();

	auto &heightsBufferNode = graph.getBufferNode("heights");
	heightsBufferNode.size  = sizeof(WaveOpticMaterial) * objectCnt;
	heightsBufferNode.create(&graph, &renderer);
	BufferMapper heightMapper(renderer.ctx.dev,
						heightsBufferNode.buffers[0]);
	auto *wave_materials = (WaveOpticMaterial *)heightMapper.data;

	for (uint32_t i = 0; i < objectCnt; ++i) {
		wave_materials[i].scale = 1.f;
		wave_materials[i].height = 0.f;
	}
}

void init_surface_diffraction(App &               app,
                              GLFWwindow *        window,
                              RenderGraph::Graph &graph,
                              Renderer &          renderer,
                              const SceneConfig & cfg)
{
	auto  &scene = app.scenes[app.active_scene];
	loadScene(
	    scene, graph, renderer, "scene", cfg.geometry_file, true);

	auto &assetNode = graph.getAssetNode("scene_geometry/scene");

	create_and_init_materials(
	    graph, renderer, "scene_geometry", "pbr_materials");
	create_and_init_surface_height(graph, renderer);

	// init_aperture_image(app, graph, renderer, "aperture");

	auto &settingsNode = graph.getBufferNode("waveoptic_settings");
	settingsNode.size += sizeof(ShaderSettings);

	auto &lightBufferNode = graph.getBufferNode("lights");
	auto &spectralLightBufferNode = graph.getBufferNode("spectral_lights");
	spectralLightBufferNode.size = sizeof(SpectralLight) * MAX_LIGHTS;
	lightBufferNode.create(&graph, &renderer);
	spectralLightBufferNode.create(&graph, &renderer);

	add_point_light(app.scenes[0], graph, renderer, PointLight{glm::vec4(0.f, 0.f, 0.f, 1.f), glm::vec4(1)});

	auto & camObj = scene.objects[app.cameras[scene.camIdx].objIdx];
	scene.transformations[camObj.transformationIdx] = glm::inverse(glm::lookAt(
	    glm::vec3(0, 4, 10.0f), glm::vec3(0, 2, 0), glm::vec3(0, 1, 0)));

	app.gui_callbacks.push_back(
	    {[&renderer, &graph, &app, &scene]() {
		     spectral_gui(app,
		                  renderer,
		                  graph.getBufferNode("spectral_lights"),
		                  settings.gpu.spectral);
		     auto idx = scene.commonGPUState.current_selection - 1;
		     if (ImGui::CollapsingHeader("Material") && idx >= 0) {
			     auto &heightsBufferNode = graph.getBufferNode("heights");
			     BufferMapper heightMapper(renderer.ctx.dev,
			                               heightsBufferNode.buffers[0]);

			     auto *heightData = (WaveOpticMaterial *)heightMapper.data;
			     material_gui(app, graph, renderer, "pbr_materials");

			     app.reset |= ImGui::SliderFloat(
			         "Height", &heightData[idx].height, 0.f, 10.f);
			     app.reset |= ImGui::SliderFloat(
			         "scale", &heightData[idx].scale, 0.f, 1.f);
		     }

		     if (ImGui::CollapsingHeader("Nanosurface")) {
				 // aperture_image_gui(app, graph, renderer, "aperture");
			 }
		     return true;
	     },
	     GuiCallbackType::PROPERTIES});

	app.update_callbacks.push_back(
	    [](RenderGraph::Graph &graph, Renderer &renderer, uint32_t idx, float) {
		    auto &settingsNode = graph.getBufferNode("waveoptic_settings");
		    {
			    BufferMapper mapper(renderer.ctx.dev,
			                        settingsNode.buffers[idx]);
			    std::memcpy(mapper.data, &settings, sizeof(ShaderSettings));
		    }
	    });
}

extern "C" {
void MT_DLL_EXPORT init(App &               app,
                        GLFWwindow *        window,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const SceneConfig & cfg);

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)
{
	init_surface_diffraction(app, window, graph, renderer, cfg);
}
}
