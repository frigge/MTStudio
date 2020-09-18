#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

bool sphere_computed{false};

void init_rt_gbuffer(App &               app,
                     GLFWwindow *        window,
                     RenderGraph::Graph &graph,
                     Renderer &          renderer,
                     const SceneConfig & cfg)
{
	loadScene(app.scenes[app.active_scene],
	          graph,
	          renderer,
	          "scene",
	          cfg.geometry_file);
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
	init_rt_gbuffer(app, window, graph, renderer, cfg);
}
}
