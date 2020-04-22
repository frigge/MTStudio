#include "glm_include.h"
#include "rendergraph.h"
#include "scene_config.h"
#include "deferred_rendering.h"

extern "C" {
void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)
{
	init_deferred_rendering(app, window, graph, renderer, cfg);
}
}
