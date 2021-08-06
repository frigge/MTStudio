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
	auto &scene = app.scenes.sub(app.active_scene);
	auto &camera = app.cameras[scene.camIdx];
	for (const char* imgName :
	     {"lf_output", "accumulation", "raw_image", "imgui/output"}) {
		auto &imgNode  = graph.getImageNode(imgName);
		imgNode.width  = camera.res.x;
		imgNode.height = camera.res.y;
	}

	auto &pNode = graph.getPipelineNode("to_lightfield/pipe");
	pNode.compute_threads = camera.res.x * camera.res.y;
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
}
}
