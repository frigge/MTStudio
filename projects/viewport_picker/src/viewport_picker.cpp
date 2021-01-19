#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct
{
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
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	if (!graph.imageNodeMap.contains(app.selected_output)) return;

	ImGui::Begin("Viewport");
	auto &imgNode = graph.getImageNode(app.selected_output.begin());
	auto &img = graph.imageStore[imgNode.idx[idx]];
	
	glm::vec2 cursor = ImGui::GetMousePos();
	glm::vec2 viewport_origin(16, 94);
	glm::vec2 px = cursor - viewport_origin;
	ImGui::Text("Selected Image: %s", imgNode.name.begin());
	ImGui::End();
}
}
