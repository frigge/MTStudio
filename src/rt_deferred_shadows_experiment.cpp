
#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct RtShadowSettings
{
	glm::vec4 direction{-1, -1, 0, 0};
	glm::vec4 color{1};
} rt_shadow_settings;
}  // namespace

void init_rt_deferred_shadows(App &               app,
                              GLFWwindow *        window,
                              RenderGraph::Graph &graph,
                              Renderer &          renderer,
                              const SceneConfig & cfg)
{
	auto &settingsNode = graph.getBufferNode("waveoptic_settings");
	settingsNode.size += sizeof(rt_shadow_settings);

	app.gui_callbacks.push_back(
	    {[]() {
		     ImGui::DragFloat3("direction",
		                       (float *)&rt_shadow_settings.direction,
		                       0.01f,
		                       -1.f,
		                       1.f);
		     rt_shadow_settings.direction = glm::vec4(
		         glm::normalize(rt_shadow_settings.direction.xyz()), 0);
		     ImGui::ColorEdit3("color", (float *)&rt_shadow_settings.color);
			 return true;
	     },
	     GuiCallbackType::PROPERTIES});

	app.update_callbacks.push_back(
	    [](RenderGraph::Graph &graph, Renderer &renderer, uint32_t idx, float) {
		    auto &       settingsNode = graph.getBufferNode("waveoptic_settings");
		    BufferMapper mapper(renderer.ctx.dev, settingsNode.buffers[idx]);
		    std::memcpy(
		        mapper.data, &rt_shadow_settings, sizeof(rt_shadow_settings));
	    });

	loadScene(
	    app.scenes[app.active_scene], graph, renderer, "scene", cfg.geometry_file);
}
