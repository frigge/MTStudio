#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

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
	auto &scene = app.scenes.sub(app.active_scene);
	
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
}
}
