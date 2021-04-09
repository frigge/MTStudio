#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "ImGuizmo.h"
#include "scene_config_parser.h"


namespace
{
struct
{
} settings;
}  // namespace

//@EXERCISE_FN 04
bool draw_3d_pos(const char *  label,
                 const Camera &cam,
                 glm::mat4     vp,
                 ImRect        rect,
                 glm::vec4     pos,
                 bool          selected,
                 bool *        hovered)
{
    // TODO implement this
    //@EXERCISE
    glm::vec2 mousePos = ImGui::GetMousePos();
    auto *    drawList = ImGui::GetWindowDrawList();
    glm::vec2 size(rect.Max.x - rect.Min.x, rect.Max.y - rect.Min.y);

    glm::vec4 screen_pos = vp * pos;
    if (screen_pos.w < cam.near) return false;

    screen_pos /= screen_pos.w;
    glm::vec2 px =
            (glm::vec2(screen_pos.x, screen_pos.y) + glm::vec2(1)) * 0.5f;
    px = glm::vec2(px.x, 1.f - px.y);
    px *= size;
    // <==

    // image pixel coordinate to screen pixel offset
    px += glm::vec2(rect.Min);

    // TODO check if pixel is inside image rect
    //@EXERCISE
    if (px.x < rect.Min.x || px.y < rect.Min.y || px.x >= rect.Max.x ||
        px.y >= rect.Max.y)
        return false;
    // <==

    *hovered     = false;
    auto  color  = IM_COL32(255, 255, 255, 255);
    float radius = 4.f;

    // TODO draw the points using the imgui drawlist api
    //@EXERCISE
    if (selected) {
        color  = IM_COL32(150, 150, 150, 255);
        radius = 3.f;
        drawList->AddText(px + glm::vec2(0, -20), color, label);
    } else {
        float dist = glm::distance(px, mousePos);

        static const float click_radius = 8.f;
        *hovered                        = dist < click_radius;
        if (*hovered) {
            radius = click_radius;
            color  = IM_COL32(170, 170, 255, 255);
            drawList->AddText(px + glm::vec2(0, -20), color, label);
        }
    }
    drawList->AddCircleFilled(px, radius, color);
    // <==

    return ImGui::IsMouseClicked(0) && *hovered;
}

//@EXERCISE_FN 04
bool transform_3d(App &            app,
                  const char *     label,
                  const Camera &   cam,
                  const glm::mat4 &view,
                  const glm::mat4 &proj,
                  const ImRect &   rect,
                  glm::mat4 *      mat,
                  bool             active,
                  bool *           hovered)
{
    if (active) {
        int operation;
        switch (app.transMode) {
            case TransformationMode::Translation:
                operation = ImGuizmo::TRANSLATE;
                break;
            case TransformationMode::Rotation: operation = ImGuizmo::ROTATE; break;
            case TransformationMode::Scale: operation = ImGuizmo::SCALE; break;
        }

        ImGuizmo::Manipulate(glm::value_ptr(view),
                             glm::value_ptr(proj),
                             (ImGuizmo::OPERATION)operation,
                             ImGuizmo::LOCAL,
                             (float *)mat);
        glm::vec4 pos = (*mat)[3];
        draw_3d_pos(label, cam, proj * view, rect, pos, true, hovered);
    } else {
        glm::vec4 pos = (*mat)[3];
        return draw_3d_pos(label, cam, proj * view, rect, pos, false, hovered);
    }
    return false;
}


void picking(App &app, RenderGraph::Graph &graph, Renderer &renderer)
{
    Vec2f px                 = ImGui::GetMousePos();
    Vec2f cursor             = px - app.viewport_origin;

    if (!graph.imageNodeMap.contains("gbuffer/objectidx")) return;
    auto  objectIdxImageNode = graph.getImageNode("gbuffer/objectidx");
    auto &objectIdxImg       = graph.imageStore[objectIdxImageNode.idx[0]];
    auto &scene              = app.scenes.sub(app.active_scene);

    cursor *= 1.f / app.viewport_image_scale;
    if (cursor.x < 0 || cursor.y < 0 || cursor.x >= objectIdxImg.width ||
        cursor.y >= objectIdxImg.height) {
        app.commonGPUState.object_under_mouse = ~0u;
        return;
    }
    Array<uint16_t> objectIdx;
    objectIdx.resize(1);
    downloadImage(renderer,
                  objectIdxImg,
                  objectIdx.begin(),
                  glm::ivec2(cursor.x, cursor.y),
                  glm::ivec2(1));
    uint32_t idx = objectIdx[0] - 1;

    ImGuiIO &io = ImGui::GetIO();
    if (io.KeyCtrl && objectIdx[0]) {
        idx                  = scene.drawIdxMap[idx];
        const auto &object   = scene.objects[idx];
        const char *name     = scene.names[object.nameIdx].begin();
        auto *      drawList = ImGui::GetWindowDrawList();
        auto        color    = IM_COL32(170, 170, 255, 255);
        drawList->AddText(px + Vec2f(0, -20), color, name);
        app.commonGPUState.object_under_mouse = objectIdx[0];
        if (ImGui::IsItemClicked()) {
            app.commonGPUState.current_selection = idx;
            return;
        }
    } else {
        app.commonGPUState.object_under_mouse = ~0u;
    }
}

typedef void(* apply_transforms_to_leaves_fn_t)(App &               app,
                                                RenderGraph::Graph &graph,
                                                Renderer &          renderer,
                                                uint32_t            objIdx,
                                                glm::mat4 * meshTransformations,
                                                PointLight *pointLights,
                                                glm::mat4   trans);

apply_transforms_to_leaves_fn_t apply_transforms_to_leaves = nullptr;

void draw_viewport(App& app, RenderGraph::Graph& graph, Renderer &renderer)
{
    // reset selection index for picking update
    app.selection_idx = 0;


    ImRect rect(app.viewport_origin, app.viewport_origin + app.viewport_size);
    ImGuizmo::SetRect(rect.Min.x, rect.Min.y, rect.Max.x, rect.Max.y);
    ImGuizmo::SetDrawlist();

    auto &      scene  = app.scenes.sub(app.active_scene);
    uint32_t    camIdx = scene.camIdx;
    const auto &cam    = app.cameras[camIdx];

    float     aspect = cam.res.x / float(cam.res.y);
    glm::mat4 proj =
            glm::perspective(glm::radians(cam.fov), aspect, cam.near, cam.far);

    auto view = glm::inverse(
            scene.transformations[scene.objects[cam.objIdx].transformationIdx]);

    bool point_hovered = false;
    {
        String str;
        str.format("%s/transformations", scene.modulePath.begin());
        if (!graph.bufferNodeMap.contains(str)) { return; }
        auto &transNode = graph.getBufferNode(str.begin());

        // TODO use the BufferMapper struct to map transNode.buffers[0]
        // into host memory.
        //@EXERCISE

        glm::mat4 * data        = nullptr;
        PointLight *pointLights = nullptr;

        if (!transNode.buffers.empty()) {
            data = (glm::mat4 *)transNode.buffers[0].map();
        }

        if (graph.bufferNodeMap.contains("lights") &&
            !graph.getBufferNode("lights").buffers.empty()) {
            auto &lightsBufferNode = graph.getBufferNode("lights");
            pointLights = (PointLight *)lightsBufferNode.buffers[0].map();
        }

        // <==
        // Data now contains the gpu transformations

        for (uint32_t i = 0; i < scene.objects.size(); ++i) {
            auto &object = scene.objects[i];
            auto  trans  = scene.transformations[object.transformationIdx];

            auto localToWorld = compute_local_to_world_space_trans(app, i);
            trans             = localToWorld * trans;
            const char *name  = scene.names[object.nameIdx].begin();

            glm::mat4 deltaTrans = trans;
            bool      show_handle =
                    object.dataIdx == ~0u ||
                    app.commonGPUState.current_selection == app.selection_idx ||
                    object.type != SceneObjectType::MESH;
            if (show_handle &&
                transform_3d(
                        app,
                        name,
                        cam,
                        view,
                        proj,
                        rect,
                        &trans,
                        app.commonGPUState.current_selection == app.selection_idx,
                        &point_hovered)) {
                app.commonGPUState.current_selection = app.selection_idx;
            }
            if (ImGuizmo::IsUsing() &&
                i == app.commonGPUState.current_selection) {
                deltaTrans = glm::inverse(deltaTrans) * trans;
                scene.transformations[object.transformationIdx] *= deltaTrans;

                apply_transforms_to_leaves(
                        app, graph, renderer, i, data, pointLights, localToWorld);
            }

            ++app.selection_idx;
        }

        if (data) { transNode.buffers[0].unmap(); }

        if (pointLights) {
            auto &lightsBufferNode = graph.getBufferNode("lights");
            lightsBufferNode.buffers[0].unmap();
        }
    }
    if (!point_hovered) { picking(app, graph, renderer); }

    app.reset |= ImGuizmo::IsUsing();
}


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

void requireExperiment(App const& app, const char* id, const char* dependency) {
    if(!app.experimentMap.contains(dependency)) {
        printf("Error initializing '%s': Required experiment '%s' could not be detected!\nMake sure it is registered in your scene file.\n", id, dependency);
        exit(-1);
    }
}

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
    requireExperiment(app, "viewport_ui", "object_loading");
    auto &experiment = app.experiments[app.experimentMap["object_loading"]];
    apply_transforms_to_leaves = experiment.get_proc_addr<apply_transforms_to_leaves_fn_t>("apply_transforms_to_leaves");
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
    if (!app.windows.set.contains("Viewport")) return;
    ImGuizmo::Enable(true);

    auto &scene = app.scenes.sub(app.active_scene);

    if (ImGui::Begin("Viewport")) {
        // extends common_viewport_gui functionality
        draw_viewport(app, graph, renderer);
    }
    ImGui::End();
}
}
