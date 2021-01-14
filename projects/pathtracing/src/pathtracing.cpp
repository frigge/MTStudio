#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace {
	struct Settings {
		glm::vec4 light1_pos;
		glm::vec4 light1_color;
		glm::vec4 light2_pos;
		glm::vec4 light2_color;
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
	auto& settingsNode = graph.getBufferNode("settings");
	settingsNode.size = sizeof(Settings);
	app.update_callbacks.push_back([&settingsNode](RenderGraph::Graph &graph, Renderer &renderer, uint32_t idx, float){
	  BufferMapper mapper(settingsNode.buffers[idx]);
	  std::memcpy(mapper.data, &settings, sizeof(Settings));
	});
	
	app.gui_callbacks.push_back({[](){
	  ImGui::ColorEdit4("Position1", (float *)&settings.light1_pos, ImGuiColorEditFlags_Float);
	  return true;
	}, GuiCallbackType::PROPERTIES});
	app.gui_callbacks.push_back({[](){
	  ImGui::ColorEdit4("Color1", (float *)&settings.light1_color, ImGuiColorEditFlags_Float);
	  return true;
	}, GuiCallbackType::PROPERTIES});
	app.gui_callbacks.push_back({[](){
	  ImGui::ColorEdit4("Position2", (float *)&settings.light2_pos, ImGuiColorEditFlags_Float);
	  return true;
	}, GuiCallbackType::PROPERTIES});
	app.gui_callbacks.push_back({[](){
	  ImGui::ColorEdit4("Color2", (float *)&settings.light2_color, ImGuiColorEditFlags_Float);
	  return true;
	}, GuiCallbackType::PROPERTIES});
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
}
}
