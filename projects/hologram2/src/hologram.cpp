#include "glm_include.h"
#include "rendergraph.h"

#include "../../spectral/src/wave_optics.h"
#include "../../aperture/src/aperture.h"
#include "scene_config.h"
#include "scene_config_parser.h"

#define MAX_HOLOGRAM_POINTS 1024

namespace
{
struct
{
	int n_hologram_points = 0;
	float dummy = 0;
	glm::vec2 holo_offset = glm::vec2(0, 0);
} settings;
struct
{
	float left{-1.f};
	float right{1.f};
	float top{1.f};
	float bottom{-1.f};
} ortho_camera;
}  // namespace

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
	auto &settingsNode =
	    graph.getBufferNode("spectral_settings/waveoptic_settings");
	settingsNode.size += sizeof(settings);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	auto &settingsNode =
	    graph.getBufferNode("spectral_settings/waveoptic_settings");
	ImGui::Begin("Properties");
	if (ImGui::CollapsingHeader("Hologram")) {
		app.reset |= ImGui::DragInt("N Hologram Positions",
		                            &settings.n_hologram_points,
		                            1,
		                            0,
		                            MAX_HOLOGRAM_POINTS);

		float min_depth = 0.f;
		float max_depth = 2.f;

		float w, h;
		{
			auto &       apertureBufferNode = graph.getBufferNode("aperture_settings");
			BufferMapper mapper(apertureBufferNode.buffers[0]);
			auto *apertureData = (Aperture*)mapper.data;
			float w   = apertureData->width * 1e-6;
			float h   = apertureData->height * 1e-6;
		}

		auto &scene     = app.scenes.sub(app.active_scene);
		auto  circleObj = scene.objects[scene.objectMap["Circle"]];
		min_depth = scene.transformations[circleObj.transformationIdx][3].z;

		glm::vec4 pmin = glm::vec4(-w / 2.f, -h / 2.f, 0.f, 1.f);
		// max_depth = glm::distance(pmin.xyz(), pmax.xyz());

		ImGui::Text("Depth Range: %f .. %f", min_depth, max_depth);
	}
	ImGui::End();

	{
		BufferMapper mapper(settingsNode.buffers[0]);
		std::memcpy((char *)mapper.data + sizeof(SpectralSettings),
		            &settings,
		            sizeof(settings));
	}
}
}
