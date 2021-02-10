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
	app.gui_callbacks.push_back( {[&app, &graph, &renderer]() {
		     if (ImGui::CollapsingHeader("Lights")) {
			     if(ImGui::Button("Add new Light")) {
				     add_point_light(app, app.scenes.sub(app.active_scene), graph, renderer, PointLight{glm::vec4(glm::ballRand(.5f) + glm::vec3(0,1,0), 1), glm::vec4(1)});
			     }
		     }
		     return false;
	     },
  GuiCallbackType::PROPERTIES}
 );
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
}
}
