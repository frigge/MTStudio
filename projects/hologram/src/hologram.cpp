#include "glm_include.h"
#include "rendergraph.h"

#include "../../spectral/src/wave_optics.h"
#include "scene_config.h"
#include "scene_config_parser.h"

#define MAX_HOLOGRAM_POINTS 1024

namespace
{
struct
{
	int n_hologram_points{0};
} settings;
}  // namespace

void init_hologram_pdf(App &               app,
                       RenderGraph::Graph &graph,
                       Renderer &          renderer)
{
	// init aperture cdf and tmp_cdf images
	auto &specleAccImageNode =
	    graph.getImageNode("speckle_accumulation");
	auto &hologramPDFImageNode =
	    graph.getImageNode("hologram/hologram_cdf_images/pdf");

	uint32_t w = specleAccImageNode.width;
	uint32_t h = specleAccImageNode.height;

	hologramPDFImageNode.width  = w;
	hologramPDFImageNode.height = h;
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
	auto &scene = app.scenes.get("hologram");
	add_point_light(app,
	                scene,
	                graph,
	                renderer,
	                PointLight{glm::vec4(0.f, 0.f, 0.4f, 1.f), glm::vec4(1)});
	init_hologram_pdf(app, graph, renderer);

	//TODO change this, just a test
	auto &gbufferRPNode = graph.getRenderPassNode("hologram/gbuffer/gbuffer");

	auto &apertureImageNode = graph.getImageNode("aperture");
	gbufferRPNode.width     = apertureImageNode.width;
	gbufferRPNode.height    = apertureImageNode.height;
	gbufferRPNode.inherit_swapchain_resolution = false;

	auto &settingsNode = graph.getBufferNode("spectral_settings/waveoptic_settings");
	settingsNode.size += sizeof(settings);

	// auto &cam   = app.cameras[scene.camIdx];
	// cam.res     = glm::ivec2(apertureImageNode.width, apertureImageNode.height);
	// auto &obj = scene.objects[cam.objIdx];
	// scene.transformations[obj.transformationIdx] = glm::inverse(glm::lookAt(
	//     glm::vec3(0, 0.0, -3.0f), glm::vec3(0), glm::vec3(0, 1, 0)));
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	auto &settingsNode = graph.getBufferNode("spectral_settings/waveoptic_settings");
	ImGui::Begin("Properties");
	if (ImGui::CollapsingHeader("Hologram")) {
		app.reset |= ImGui::DragInt("N Hologram Positions",
		                            &settings.n_hologram_points,
		                            1,
		                            0,
		                            MAX_HOLOGRAM_POINTS);
		}
	ImGui::End();

	{
		BufferMapper mapper(settingsNode.buffers[idx]);
		std::memcpy((char*)mapper.data + sizeof(SpectralSettings), &settings, sizeof(settings));
	}
}
}
