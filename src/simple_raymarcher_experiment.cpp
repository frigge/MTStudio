#include "glm_include.h"
#include "rendergraph.h"
#include "scene_config.h"
#include "scene_config_parser.h"

namespace {
bool sphere_computed{false};
}

void init_simple_raymarcher(App &               app,
                            GLFWwindow *        window,
                            RenderGraph::Graph &graph,
                            Renderer &          renderer,
                            const SceneConfig & cfg)
{
	loadScene(app,
	          graph,
	          renderer,
	          "scene_geometry",
	          "scene",
	          cfg.geometry_file.begin());

	auto &volumeImageNode = graph.getImageNode("volume");
	auto &spherePipelineNode =
		graph.getPipelineNode("sphere_volume/pipe");
	spherePipelineNode.compute_threads =
	    volumeImageNode.width * volumeImageNode.height * volumeImageNode.depth;

	uint32_t queueIdx     = graph.createRenderQueue("sphere_volume/rp");
	auto &   computeQueue = graph.queues[queueIdx];

	app.update_callbacks.push_back(
	    [computeQueue](RenderGraph::Graph &graph,
	                   Renderer &          renderer,
	                   uint32_t            idx,
	                   float) {
		    if (!sphere_computed) {
			    // create sphere volume

			    {
				    OneShotCommandBuffer cmd{renderer.ctx.dev,
				                             renderer.ctx.commandPool,
				                             renderer.ctx.graphicsQueue};

					renderer.executeQueue(cmd.cmd, computeQueue, idx);
			    }
			    sphere_computed = true;
		    }
	    });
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
	init_simple_raymarcher(app, window, graph, renderer, cfg);
}
}
