#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct alignas(16) Aperture
{
	glm::vec4 right{1, 0, 0, 0.0};
	glm::vec4 up{0, 1, 0, 0.0};
	glm::vec4 normal{0, 0, 1, 0.0};
	glm::vec4 pos{0, 0, 0.4, 1.0};
	float     width{10.f};
	float     height{10.f};
	float     importance_sampling{1.f};
};

struct
{
	Aperture gpu_aperture_settings;
	bool symmetric_aperture{true};
} settings;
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
	app.gui_callbacks.push_back(
	    {[&renderer, &graph, &app]() {
		     if (ImGui::CollapsingHeader("Aperture")) {
			     app.reset |= ImGui::Checkbox("symmetric_aperture",
			                                  &settings.symmetric_aperture);
			     app.reset |= ImGui::DragFloat(
			         settings.symmetric_aperture ? "aperture_size"
			                                     : "aperture_width",
			         &settings.gpu_aperture_settings.width,
			         0.01f,
			         0.0f,
			         100.f);
			     if (!settings.symmetric_aperture) {
				     app.reset |= ImGui::DragFloat(
				         "aperture_height",
				         &settings.gpu_aperture_settings.height,
				         0.01f,
				         0.0f,
				         100.f);
			     } else {
				     settings.gpu_aperture_settings.height =
				         settings.gpu_aperture_settings.width;
			     }
			     bool importance_sampling =
			         settings.gpu_aperture_settings.importance_sampling;
			     app.reset |= ImGui::Checkbox("Importance Sampling",
			                                  &importance_sampling);
			     settings.gpu_aperture_settings.importance_sampling =
			         importance_sampling;
		     }
		     return false;
	     },
	     GuiCallbackType::PROPERTIES});
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
		auto &apertureSettingsNode = graph.getBufferNode("spectral_settings/aperture_settings");
		BufferMapper mapper(apertureSettingsNode.buffers[0]);
		std::memcpy(
		    mapper.data, &settings.gpu_aperture_settings, sizeof(Aperture));
}
}
