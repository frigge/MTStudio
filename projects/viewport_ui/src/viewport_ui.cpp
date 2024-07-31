#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"
#include "ImGuizmo.h"

#define TRANSFORMATION_INTERFACE_IMPL
#include "../../scene_outliner/src/transform_hierarchy.h"

#define EXECUTION_ENGINE_INTERFACE_IMPL
#include "../../utils/execution_engine/src/execution_engine.h"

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
// @EXERCISE_FN 04
bool draw_3d_pos(const char *  label,
                 const Camera &cam,
                 glm::mat4     vp,
                 ImRect        rect,
                 glm::vec4     pos,
                 bool          selected,
                 bool *        hovered)
{
    // EXERCISE_TODO implement this
    // @EXERCISE delete this ==>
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

    // EXERCISE_TODO check if pixel is inside image rect
    // @EXERCISE delete this ==>
    if (px.x < rect.Min.x || px.y < rect.Min.y || px.x >= rect.Max.x ||
    px.y >= rect.Max.y)
        return false;
    // <==

    *hovered     = false;
    auto  color  = IM_COL32(255, 255, 255, 255);
    float radius = 4.f;

    // EXERCISE_TODO draw the points using the imgui drawlist api
    // @EXERCISE delete this ==>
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

// @EXERCISE_FN 04
bool transform_3d(App &app,
                  const char *label,
                  const Camera &cam,
                  const glm::mat4 &view,
                  const glm::mat4 &proj,
                  const ImRect &rect,
                  glm::mat4 *mat,
                  bool active,
                  bool *hovered)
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
    Vec2f px = ImGui::GetMousePos();
    Vec2f cursor = px - app.viewport_origin;

    if (!graph.imageNodeMap.contains("gbuffer/objectidx")) return;
    auto objectIdxImageNode = graph.getImageNode("gbuffer/objectidx");
    auto &objectIdxImg = objectIdxImageNode.getImage();
    auto &scene = app.scenes.sub(app.active_scene);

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
        // idx = scene.drawIdxMap[idx];
        const auto &object = scene.objects.sub(idx);
		const char *name     = scene.objects.keys[object.idx].begin();
		auto       *drawList = ImGui::GetWindowDrawList();
		auto color = IM_COL32(170, 170, 255, 255);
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

void draw_viewport(App &app, RenderGraph::Graph &graph, Renderer &renderer)
{
    // reset selection index for picking update
    app.selection_idx = 0;

	ImRect rect(ImVec2(-ImGui::GetScrollX(), -ImGui::GetScrollY()),
	            app.viewport_origin + Vec2f(app.viewport_size));
	ImGuizmo::SetRect(rect.Min.x, rect.Min.y, rect.Max.x, rect.Max.y);
	ImGuizmo::SetDrawlist();

    auto &scene = app.scenes.sub(app.active_scene);
    uint32_t camIdx = scene.camIdx;
    const auto &cam = app.cameras[camIdx];

    float aspect = cam.res.x / float(cam.res.y);
    glm::mat4 proj =
            glm::perspective(glm::radians(cam.fov), aspect, cam.near, cam.far);

	auto view = glm::inverse(scene.transformations[cam.objIdx]);

	bool point_hovered = false;
    {
        String str;
        str.format("%s/transformations", scene.modulePath.begin());
        if (!graph.bufferNodeMap.contains(str)) { return; }
        auto &transNode = graph.getBufferNode(str.begin());

// EXERCISE_TODO use the BufferMapper struct to map transNode.buffers[0]
//               into host memory.
// @EXERCISE delete this ==>

        glm::mat4 *data = nullptr;
        PointLight *pointLights = nullptr;
        AreaLight *areaLights = nullptr;

        if (!transNode.buffers.empty()) {
            data = (glm::mat4 *) transNode.buffers[0].map();
        }

        if (graph.bufferNodeMap.contains("lights") &&
            !graph.getBufferNode("lights").buffers.empty()) {
            pointLights =
                    (PointLight *) graph.getBufferNode("lights").buffers[0].map();
        }
        if (graph.bufferNodeMap.contains("area_lights") &&
            !graph.getBufferNode("area_lights").buffers.empty()) {
            areaLights =
                    (AreaLight *) graph.getBufferNode("area_lights").buffers[0].map();
        }

// <==
// Data now contains the gpu transformations

        for (uint32_t i = 0; i < scene.objects.size(); ++i) {
            auto &object = scene.objects.sub(i);
            auto trans = scene.transformations[object.idx];

            auto localToWorld = compute_local_to_world_space_trans(app, i);
            trans = localToWorld * trans;
            const char *name = scene.objects.keys[object.idx].begin();

            glm::mat4 deltaTrans = trans;
            bool show_handle =
                    object.dataIdx == ~0u ||
                    app.commonGPUState.current_selection == app.selection_idx ||
                    object.type != SceneObjectType::MESH;
            if (show_handle &&
                transform_3d(app,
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
                scene.transformations[object.idx] *= deltaTrans;

				if (app.experiments.contains("execution_engine")) {
					auto *engine = ExecutionEngine::get_engine();
					auto &name = scene.objects.keys[object.idx];
					const auto &obj    = scene.objects.sub(object.idx);
					if (engine->nodes.contains("Scene")) {
						ExecutionEngine::mark_dirty("Scene");
					}
					if (engine->nodes.contains("Lights") &&
					    (obj.type == SceneObjectType::POINTLIGHT ||
					     obj.type == SceneObjectType::RECTLIGHT)) {
						ExecutionEngine::mark_dirty("Lights");
					}
					if (engine->nodes.contains("Camera") &&
					    obj.type == SceneObjectType::CAMERA) {
						ExecutionEngine::mark_dirty("Camera");
					}
					if (engine->nodes.contains("Objects") &&
					    obj.type == SceneObjectType::OBJECT) {
						ExecutionEngine::mark_dirty("Objects");
					}
					if (engine->nodes.contains(name)) {
						ExecutionEngine::mark_dirty(name);
					}
				} else {
					Transformation::apply_xforms(app,
					                             graph,
					                             renderer,
					                             i,
					                             data,
					                             pointLights,
					                             areaLights,
					                             localToWorld);

					app.reset |= ImGuizmo::IsUsing();
				}
			}

			++app.selection_idx;
        }

        if (data) { transNode.getBuffer().unmap(); }

        if (pointLights) { graph.getBufferNode("lights").getBuffer().unmap(); }
        if (areaLights) {
            graph.getBufferNode("area_lights").getBuffer().unmap();
        }
    }
    if (!point_hovered) { picking(app, graph, renderer); }
}


void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
	TRANSFORMATION_INIT_INTERFACE(app);
	EXECUTION_ENGINE_INIT_INTERFACE(app);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	if (!app.imgui_windows.set.contains("Viewport")) return;
	ImGuizmo::Enable(true);

	auto &scene = app.scenes.sub(app.active_scene);

	if (ImGui::Begin("Viewport")) {
		ImGui::BeginChild("ViewportImage",
		                  ImVec2(0, 0),
		                  false,
		                  ImGuiWindowFlags_NoScrollbar |
		                      ImGuiWindowFlags_NoScrollbar |
		                      ImGuiWindowFlags_NoScrollWithMouse);
		if (!app.scenes.list.empty()) { draw_viewport(app, graph, renderer); }
		ImGui::EndChild();
	}
	ImGui::End();
}
}
