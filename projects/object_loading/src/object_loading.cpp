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
	bool recenter = false;
	for (auto node : cfg.nodes) {
		if (node.type_string != "Scene") continue;
		auto sceneIdx = app.scenes.list.size();
		app.scenes.insert(node.name, Scene());
		auto &scene = app.scenes.sub(sceneIdx);
		scene.modulePath = "scene_geometry";
		scene.camIdx     = 0;

		add_camera(
		    app,
		    scene,
		    Camera(),
		    glm::inverse(glm::lookAt(
		        glm::vec3(0, 1.0, -0.6f), glm::vec3(0), glm::vec3(0, 1, 0))));

		auto width             = renderer.ctx.swapchain.width;
		auto height            = renderer.ctx.swapchain.height;
		app.cameras.last().res = glm::ivec2(width, height);

		for (auto kv : node.settings) {
			if (kv.key == "geometry") {
				geometryFile = kv.value;
			}
			if (kv.key == "recenter") {
				recenter = cfg::parse_bool(kv.value);
			}
			if (kv.key == "asset_modulepath") {
				scene.modulePath = kv.value;
			}
		}
	}
	if (!geometryFile.empty())
		loadScene(app.scenes.list[app.active_scene],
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
