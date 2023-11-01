#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

// Optional: When using the execution_engine, this include is needed,
// the EXECUTION_ENGINE_INIT_INTERFACE callback needs to be called and
// the eval callback CAN be used. mark_dirty needs to be called in the
// update callback to signal changes and mark_finished needs to be
// called in the eval function.

// #define EXECUTION_ENGINE_INTERFACE_IMPL
// #include "../../utils/execution_engine/src/execution_engine.h"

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

// void MT_DLL_EXPORT eval(App &                    app,
//                         RenderGraph::Graph &     graph,
//                         Renderer &               renderer,
//                         ExecutionEngine::Engine *engine,
//                         uint32_t                 nIdx);

// Optional
// void MT_DLL_EXPORT destruct();

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
	// EXECUTION_ENGINE_INIT_INTERFACE(app);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	// if you want your node to be executed, mark it as dirty in the update fn
	// ExecutionEngine::mark_dirty("node_name");
}

// void eval(App                     &app,
//           RenderGraph::Graph      &graph,
//           Renderer                &renderer,
//           ExecutionEngine::Engine *engine,
//           uint32_t                 nIdx)
// {
//  // modules can have multiple nodes associated with it
// 	if (engine->nodes.sub(nIdx).name == "node_name") {
// 		// ... work
// 		ExecutionEngine::mark_finished(nIdx);
// 	}
// }

// void destruct()
// {
// }

}
