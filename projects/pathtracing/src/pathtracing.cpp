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
//	auto& commandNode = graph.getBufferNode("command");
//	auto& throughputImage = graph.getImageNode("throughput");
//	vkCmdClearColorImage(commandNode,
//	                     throughputImage,
//	                     VK_IMAGE_LAYOUT_GENERAL,
//	                     glm::vec4(0),
//	                     );
	
	auto &scene = app.scenes.sub(app.active_scene);
	
	auto& settingsNode = graph.getBufferNode("settings");
	settingsNode.size = sizeof(Settings);
	
	const PointLight red{glm::vec4(0,1,0,1), glm::vec4(1,0,0,1)};
	add_point_light(app, scene, graph, renderer, red);
	const PointLight green{glm::vec4(1,3,1,1), glm::vec4(0,1,0,1)};
	add_point_light(app, scene, graph, renderer, green);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	auto& settingsNode = graph.getBufferNode("settings");
	BufferMapper mapper(settingsNode.buffers[idx]);
	std::memcpy(mapper.data, &settings, sizeof(Settings));
	
	ImGui::Begin("Properties");
	if (ImGui::CollapsingHeader("Placeholder Lights")) {
		app.reset |= ImGui::ColorEdit4("Position1", (float *)&settings.light1_pos, ImGuiColorEditFlags_Float);
		app.reset |= ImGui::ColorEdit4("Color1", (float *)&settings.light1_color, ImGuiColorEditFlags_Float);
		app.reset |= ImGui::ColorEdit4("Position2", (float *)&settings.light2_pos, ImGuiColorEditFlags_Float);
		app.reset |= ImGui::ColorEdit4("Color2", (float *)&settings.light2_color, ImGuiColorEditFlags_Float);
	}
	ImGui::End();
}
}
