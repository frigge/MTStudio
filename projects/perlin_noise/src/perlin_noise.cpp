#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace {
	struct PerlinSettings
	{
		glm::ivec2 n{4};
		int octaves = 1;
	} perlin_settings;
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
	auto &perlinSettingsNode = graph.getBufferNode("perlin_settings");
	perlinSettingsNode.size = sizeof(perlin_settings);

	// app.gui_callbacks.push_back(
	//     {[&renderer, &graph, &app]() {
	// 		 if (ImGui::CollapsingHeader("perlin noise settings")) {
	// 			 app.reset |= ImGui::DragInt2("perlin repeat", (int*)&perlin_settings.n, 1);
	// 			 app.reset |= ImGui::DragInt("Octaves", (int*)&perlin_settings.octaves, 1, 1, 10);
	// 		 }
	// 		 return true;
	// 	 }, GuiCallbackType::PROPERTIES});
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	auto &       settingsNode = graph.getBufferNode("perlin_settings");
	BufferMapper mapper(settingsNode.buffers[idx]);
	std::memcpy(mapper.data, &perlin_settings, sizeof(perlin_settings));
}
}
