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
	String geometryFile;
	bool recenter = false;r
	for (auto node : cfg.nodes) {
		if (node.type_string != "Scene") continue;
		for (auto kv : node.settings) {
			if (kv.key == "geometry") {
				geometryFile = kv.value;
			}
			if (kv.key == "recenter") {
				recenter = cfg::parse_bool(kv.value);
			}
		}
	}
	if (!geometryFile.empty())
		loadScene(app.scenes[app.active_scene],
		          graph,
		          renderer,
		          "scene",
		          geometryFile,
		          recenter);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
}
}
