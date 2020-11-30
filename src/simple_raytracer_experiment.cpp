#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace {
	struct Settings{
		glm::vec4 color;
	} settings;
}

void init_raytracer(App &               app,
                   GLFWwindow *        window,
                   RenderGraph::Graph &graph,
                   Renderer &          renderer,
                   const SceneConfig & cfg)
{
	auto& settingsNode = graph.getBufferNode("settings");
	settingsNode.size = sizeof(Settings);
	app.update_callbacks.push_back([&settingsNode](RenderGraph::Graph &graph, Renderer &renderer, uint32_t idx, float){
		BufferMapper mapper(renderer.ctx.dev, settingsNode.buffers[idx]);
		std::memcpy(mapper.data, &settings, sizeof(Settings));
	});
	
	app.gui_callbacks.push_back({[](){
		ImGui::ColorEdit4("Color", (float *)&settings.color, ImGuiColorEditFlags_Float);
		return true;
	}, GuiCallbackType::PROPERTIES});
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
	init_raytracer(app, window, graph, renderer, cfg);
}
}
