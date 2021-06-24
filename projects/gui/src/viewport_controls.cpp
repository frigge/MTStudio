#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "ImGuizmo.h"
#include "scene_config_parser.h"
#include "object_manipulation.h"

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

void draw_viewport(App &app, RenderGraph::Graph &graph, Renderer &renderer) {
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
		AreaLight * areaLights  = nullptr;

		if (!transNode.buffers.empty()) {
            data = (glm::mat4 *)transNode.buffers[0].map();
        }

        if (graph.bufferNodeMap.contains("lights") &&
            !graph.getBufferNode("lights").buffers.empty()) {
			pointLights =
			    (PointLight *)graph.getBufferNode("lights").buffers[0].map();
		}
		if (graph.bufferNodeMap.contains("area_lights") &&
            !graph.getBufferNode("area_lights").buffers.empty()) {
			areaLights =
			    (AreaLight *)graph.getBufferNode("area_lights").buffers[0].map();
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

				apply_transforms_to_leaves(app,
				                           graph,
				                           renderer,
				                           i,
				                           data,
				                           pointLights,
				                           areaLights,
				                           localToWorld);
			}

			++app.selection_idx;
        }

        if (data) { transNode.buffers[0].unmap(); }

		if (pointLights) { graph.getBufferNode("lights").buffers[0].unmap(); }
		if (areaLights) {
			graph.getBufferNode("area_lights").buffers[0].unmap();
		}
	}
	if (!point_hovered) { picking(app, graph, renderer); }

    app.reset |= ImGuizmo::IsUsing();
}

glm::mat3 yawCamera(float value)
{
    auto axis = glm::vec3(0, 1, 0);

    glm::mat3 rotation =
            glm::mat3(glm::rotate(glm::mat4(1), value * PI * -2.f, axis));

    return rotation;
}

glm::mat3 pitchCamera(glm::mat4 const &camModel, float value)
{
    auto      axis = glm::vec3(camModel[0]);
    glm::mat3 rotation =
            glm::mat3(glm::rotate(glm::mat4(1), value * PI * -1.f, axis));

    return rotation;
}

void updateCamera(App &               app,
                  GLFWwindow *        window,
                  RenderGraph::Graph &graph,
                  Renderer &          renderer,
                  float               delta,
                  float               sensitivity)
{
	glm::dvec2 pos;
	glfwGetCursorPos(window, &pos.x, &pos.y);
	glm::vec2 newpos(pos);

	auto &    scene  = app.scenes.sub(app.active_scene);
	auto &    cam    = app.cameras[scene.camIdx];
	auto &    camobj = scene.objects[cam.objIdx];
	auto &    model  = scene.transformations[camobj.transformationIdx];
	glm::mat3 rotation(model);
	glm::vec4 translation = model[3];

	app.state.mouse.moved = false;
	if (app.state.mouse.captured) {
		glm::ivec2 size;
		glfwGetWindowSize(window, &size.x, &size.y);

		glm::vec2 dist        = newpos - app.state.mouse.pos;
		app.state.mouse.moved = glm::dot(dist, dist) > 0.1f;

		dist /= glm::vec2(size);
		dist *= sensitivity;

		auto yaw   = yawCamera(dist.x);
		auto pitch = pitchCamera(model, dist.y);
		model      = yaw * pitch * rotation;
	}

	glm::vec3 x = rotation[0];
	glm::vec3 y = rotation[1];
	glm::vec3 z = rotation[2];
	x *= cam.speed * delta;
	y *= cam.speed * delta;
	z *= cam.speed * delta;

	bool key_pressed = false;
	if (app.state.keyboard.pressed[GLFW_KEY_W]) {
		cam.vel -= z;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_S]) {
		cam.vel += z;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_A]) {
		cam.vel -= x;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_D]) {
		cam.vel += x;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_Q]) {
		cam.vel -= y;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_E]) {
		cam.vel += y;
		key_pressed = true;
	}

	if (!key_pressed) cam.vel += cam.vel * -1.f * std::min(0.999999999f, 1.0f);

	if (glm::length(cam.vel) > 10.f) cam.vel = glm::normalize(cam.vel) * 10.f;

	translation += glm::vec4(cam.vel * delta, 0);
	model[3] = translation;

	updateCameraBuffer(app, graph, renderer, cam, renderer.currentFrame);

	app.state.mouse.pos = newpos;
}
