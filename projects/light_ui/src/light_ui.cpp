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
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	ImGui::Begin("Properties");
	if (ImGui::CollapsingHeader("Lights")) {
        if (ImGui::Button("Add Light")) {
            add_point_light(
                app, app.scenes.sub(app.active_scene), graph, renderer, {});
        }
        if (ImGui::Button("Add Light @Cam")) {
            auto &scene = app.scenes.sub(app.active_scene);
            auto &camobj = scene.objects[app.cameras[scene.camIdx].objIdx];
            auto &model  = scene.transformations[camobj.transformationIdx];
            add_point_light(
                app, app.scenes.sub(app.active_scene), graph, renderer, {model[3]});
        }
	}
	ImGui::End();
}
}
