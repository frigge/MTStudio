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
	    ImGui::LabelText("Max Lights", "%i", MAX_LIGHTS);
	    ImGui::LabelText("Active Lights", "%i", app.commonGPUState.numLights);
	    ImGuiButtonFlags_ allowAdding = app.commonGPUState.numLights < MAX_LIGHTS ? ImGuiButtonFlags_None : ImGuiButtonFlags_Disabled;
        if (ImGui::ButtonEx("Add Light", ImVec2(0), allowAdding)) {
            add_point_light(
                app, app.scenes.sub(app.active_scene), graph, renderer, {});
        }
        ImGui::SameLine();
        if (ImGui::ButtonEx("Add Light @Cam", ImVec2(0), allowAdding)) {
            auto &scene = app.scenes.sub(app.active_scene);
            auto &camobj = scene.objects[app.cameras[scene.camIdx].objIdx];
            auto model  = scene.transformations[camobj.transformationIdx];
            add_point_light(
                app, app.scenes.sub(app.active_scene), graph, renderer, {model[3]});
        }
	}
	ImGui::End();
}
}
