#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "hmd_presenter.h"

OpenVRContext* g_openVRContext = nullptr;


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
  g_openVRContext  = new OpenVRContext();
  if (g_openVRContext->init()) {
    printf("SUCCESS\n");
  }
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
  if (!g_openVRContext || !g_openVRContext->isOpen()) return;
	g_openVRContext->present(idx);
  (VkQueue_T *)renderer.ctx.presentQueue;
}
}
