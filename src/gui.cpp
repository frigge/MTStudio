#include <vector>

#include "scene_config.h"

#include "glm/gtc/type_ptr.hpp"

#include "gui.h"
#include "ImGuizmo.h"

bool draw_3d_pos(const char *label, glm::mat4 vp, ImRect rect, glm::vec4 pos, bool selected)
{
	glm::vec2 mousePos = ImGui::GetMousePos();
	auto * drawList = ImGui::GetWindowDrawList();
	glm::vec2 size(rect.Max.x - rect.Min.x, rect.Max.y - rect.Min.y);

	glm::vec4 screen_pos = vp * pos;
	screen_pos /= screen_pos.w;
	glm::vec2 px =
	    (glm::vec2(screen_pos.x, screen_pos.y) + glm::vec2(1)) * 0.5f;
	px = glm::vec2(px.x, 1.f - px.y);
	px *= size;

	px += glm::vec2(rect.Min);

	if (px.x < rect.Min.x || px.y < rect.Min.y || px.x >= rect.Max.x ||
	    px.y >= rect.Max.y)
		return false;

	drawList->AddText(
		px + glm::vec2(0, -20), IM_COL32(255, 255, 255, 255), label);

	bool  hovered = false;
	auto  color   = IM_COL32(255, 255, 255, 255);
	float radius  = 4.f;
	if (selected) {
		color  = IM_COL32(150, 150, 150, 255);
		radius = 3.f;
	} else {
		float dist = glm::distance(px, mousePos);

		static const float click_radius = 8.f;
		hovered                         = dist < click_radius;
		if (hovered) {
			radius = click_radius;
			color  = IM_COL32(170, 170, 255, 255);
		}
	}
	drawList->AddCircleFilled(px, radius, color);

	return ImGui::IsMouseClicked(0) && hovered;
}

bool transform_3d(App &            app,
                  const char *     label,
                  const glm::mat4 &view,
                  const glm::mat4 &proj,
                  const ImRect &   rect,
                  glm::mat4 *      mat,
                  bool             active)
{
	if (active) {
		int operation;
		switch(app.transMode) {
		case TransformationMode::Translation:
			operation = ImGuizmo::TRANSLATE;
			break;
		case TransformationMode::Rotation:
			operation = ImGuizmo::ROTATE;
			break;
		case TransformationMode::Scale:
			operation = ImGuizmo::SCALE;
			break;
		}

		ImGuizmo::Manipulate(glm::value_ptr(view),
		                     glm::value_ptr(proj),
							 (ImGuizmo::OPERATION)operation,
		                     ImGuizmo::WORLD,
		                     (float*)mat,
		                     NULL,
		                     NULL);
		glm::vec4 pos = (*mat)[3];
		draw_3d_pos(label, proj * view, rect, pos, true);
	}
	else {
		glm::vec4 pos = (*mat)[3];
		return draw_3d_pos(label, proj * view, rect, pos, false);
	}
	return false;
}
