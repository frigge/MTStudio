#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

void init_forward_rendering(App &               app,
                            GLFWwindow *        window,
                            RenderGraph::Graph &graph,
                            Renderer &          renderer,
                            const SceneConfig & cfg)
{
	loadScene(graph, renderer, "scene_geometry", "scene", cfg.geometry_file);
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
	init_forward_rendering(app, window, graph, renderer, cfg);
}
}
