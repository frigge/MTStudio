
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "spline_animation.h"

namespace
{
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

glm::mat3 pixel_transformation(glm::vec2 draw_offset,
                               glm::vec2 draw_size,
                               glm::vec2 min,
                               glm::vec2 max)
{
	glm::mat3 t(1);
	t[2][0] = draw_offset.x - (draw_size.x * min.x) / (max.x - min.x);
	t[2][1] =
	    (draw_size.y * min.y) / (max.y - min.y) + draw_offset.y + draw_size.y;

	t[0][0] = draw_size.x / (max.x - min.x);
	t[1][1] = -draw_size.y / (max.y - min.y);
	return t;
}

struct Curve
{
	glm::vec2 p0;
	glm::vec2 p1;
	glm::vec2 p2;
	glm::vec2 p3;
};

glm::vec2 bezier_segment(Curve c, float t)
{
	//limit tangents
	c.p2.x = std::max(c.p2.x, c.p0.x);
	c.p1.x = std::min(c.p1.x, c.p3.x);

	auto p01 = glm::mix(c.p0, c.p1, t);
	auto p12 = glm::mix(c.p1, c.p2, t);
	auto p23 = glm::mix(c.p2, c.p3, t);

	return glm::mix(glm::mix(p01, p12, t), glm::mix(p12, p23, t), t);
}

void Animation::add(float t, float v)
{
	size_t    idx = points.size();
	Keyframe  keyframe;
	glm::vec2 keyframe_point(t, v);

	keyframe.key           = idx;
	keyframe.tangent_start = idx + 1;
	keyframe.tangent_end   = idx + 2;

	points.add(keyframe_point);
	points.add(keyframe_point);
	points.add(keyframe_point);
	keyframes.add(keyframe);
}

void Animation::remove(size_t idx)
{
	Keyframe tmp = keyframes[idx];

	points.remove(tmp.key);
	points.remove(tmp.tangent_start);
	points.remove(tmp.tangent_end);

	keyframes.remove(idx);
	if (idx == keyframes.size()) {
		points[keyframes.last().tangent_end] = points[keyframes.last().key];
		return;
	}

	for (int i = tmp.key; i < points.size() - 5; i += 3) {
		auto tmp0 = points[i + 3];
		auto tmp1 = points[i + 4];
		auto tmp2 = points[i + 5];

		points[i + 3] = points[i];
		points[i + 4] = points[i + 1];
		points[i + 5] = points[i + 2];

		points[i]     = tmp0;
		points[i + 1] = tmp1;
		points[i + 2] = tmp2;
	}

	keyframes[idx].key -= 3;
	keyframes[idx].tangent_start -= 3;
	keyframes[idx].tangent_end -= 3;
	for (int i = idx; i < keyframes.size() - 1; ++i) {
		auto tmp = keyframes[i + 1];
		tmp.key -= 3;
		tmp.tangent_start -= 3;
		tmp.tangent_end -= 3;

		keyframes[i + 1] = keyframes[i];
		keyframes[i]     = tmp;
	}

	if (idx == 0) { points[1] = points[0]; }
}

void Animation::insert(glm::vec2 p)
{
	size_t s   = 0;
	size_t e   = keyframes.size();
	size_t idx = s;
	float  x   = relative_t(p.x) + start();
	while (true) {
		if ((e - s) <= 1) {
			idx = s;
			break;
		}
		idx = int(s + (e - s) * 0.5f);
		if (x > (points[keyframes[idx].key].x)) {
			s = idx;
		} else {
			e = idx;
		}
	}
	Keyframe k = keyframes[idx];
	points.insert(idx * 3, p);
	points.insert(idx * 3, p);
	points.insert(idx * 3, p);
	keyframes.insert(idx, k);

	for (int i = idx + 1; i < keyframes.size(); ++i) {
		keyframes[i].key += 3;
		keyframes[i].tangent_start += 3;
		keyframes[i].tangent_end += 3;
	}
}

float Animation::eval(float time) const
{
	size_t s   = 0;
	size_t e   = keyframes.size();
	size_t idx = s;
	float  x   = relative_t(time) + start();
	while (true) {
		if ((e - s) <= 1) {
			idx = s;
			break;
		}
		idx = int(s + (e - s) * 0.5f);
		if (x > (points[keyframes[idx].key].x)) {
			s = idx;
		} else {
			e = idx;
		}
	}

	Curve c;
	c.p0 = points[keyframes[idx].key];
	c.p1 = points[keyframes[idx].tangent_end];
	c.p2 = points[keyframes[idx + 1].tangent_start];
	c.p3 = points[keyframes[idx + 1].key];

	float     t = (x - c.p0.x) / abs(c.p3.x - c.p0.x);
	glm::vec2 b = bezier_segment(c, t);
	for (int i = 0; i < 128 && (abs(b.x - time) > .0001f); ++i) {
		Curve newc = c;
		if (b.x > time) {
			newc.p0 = c.p0;
			newc.p1 = glm::mix(c.p0, c.p1, t);
			newc.p2 = glm::mix(newc.p1, glm::mix(c.p1, c.p2, t), t);
			newc.p3 = b;
		} else {
			newc.p3 = c.p3;
			newc.p2 = glm::mix(c.p2, c.p3, t);
			newc.p1 = glm::mix(glm::mix(c.p1, c.p2, t), newc.p2, t);
			newc.p0 = b;
		}
		c = newc;
		if (abs(c.p3.x - c.p0.x) < .0001f) {
			b = c.p0;
			break;
		}
		t = (x - c.p0.x) / abs(c.p3.x - c.p0.x);
		b = bezier_segment(c, t);
	}
	return b.y;
}

float Animation::start() const
{
	if (points.empty()) return 0;
	return points[keyframes[0].key].x;
}

float Animation::end() const
{
	if (points.empty()) return 0;
	return points[keyframes.last().key].x;
}

float Animation::relative_t(float t_abs) const
{
	if (keyframes.size() < 2) return t_abs;
	if (abs(end() - start()) < FLT_EPSILON) return 0;
	return fmodf(t_abs - start(), end() - start());
}

void draw_bezier_segment(const glm::mat3 &xform,
                         const Curve &    curve,
                         ImColor          color,
                         uint32_t         segments)
{
	auto drawList = ImGui::GetWindowDrawList();
	glm::vec2 a = (xform * glm::vec3(curve.p0, 1)).xy();
	float     step = 1.f / float(segments);
	for (uint32_t i = 1; i <= segments; ++i) {
		float t = float(i) * step;
		glm::vec2 b = (xform * glm::vec3(bezier_segment(curve, t), 1)).xy();
		drawList->AddLine(a, b, color);
		a = b;
	}
}

void draw_control_points(Animation &anim,
                         glm::mat3  transformation,
                         uint32_t & selected_pt_idx,
						 glm::vec2 &min,
						 glm::vec2 &max)
{
	static auto     yellow         = IM_COL32(255, 255, 0, 255);
	static auto     grey           = IM_COL32(150, 150, 150, 255);
	static auto     selected_color = IM_COL32(200, 200, 255, 255);
	static auto     default_color  = IM_COL32(200, 200, 200, 255);
	static uint32_t clicked_pt_idx = ~0u;

	auto drawList = ImGui::GetWindowDrawList();
	auto mousePos = glm::vec2(ImGui::GetMousePos());
	static glm::vec2 lastMousePos;

	if (clicked_pt_idx < ~0u) {
		auto offset = (glm::inverse(transformation) *
		               glm::vec3(mousePos - lastMousePos, 0))
		                  .xy();

		ImGuiIO io = ImGui::GetIO();
		if (io.KeyCtrl) {
			offset.x = 0;
		}
		if (io.KeyShift) {
			offset.y = 0;
		}
		anim.points[clicked_pt_idx] += offset;

		bool        is_point_on_spline = (clicked_pt_idx % 3) == 0;
		size_t      kidx               = clicked_pt_idx / 3;
		const auto &keyframe           = anim.keyframes[kidx];
		auto &      kp                 = anim.points[keyframe.key];
		auto &      p                  = anim.points[clicked_pt_idx];
		if (is_point_on_spline) {
			anim.points[keyframe.tangent_start] += offset;
			anim.points[keyframe.tangent_end] += offset;

			if (kidx < anim.keyframes.size() - 1) {
				const auto &nk = anim.keyframes[kidx + 1];
				if (p.x > anim.points[nk.key].x) {
					//swap next and current
					auto tmp                  = anim.points[nk.key];
					anim.points[nk.key]       = anim.points[keyframe.key];
					anim.points[keyframe.key] = tmp;
					tmp                       = anim.points[nk.tangent_start];
					anim.points[nk.tangent_start] =
					    anim.points[keyframe.tangent_start];
					anim.points[keyframe.tangent_start] = tmp;
					tmp = anim.points[nk.tangent_end];
					anim.points[nk.tangent_end] =
					    anim.points[keyframe.tangent_end];
					anim.points[keyframe.tangent_end] = tmp;

					clicked_pt_idx += 3;
				}
			} if (kidx > 0) {
				const auto &pk = anim.keyframes[kidx - 1];
				if (p.x < anim.points[pk.key].x) {
					//swap last and current
					auto tmp                  = anim.points[pk.key];
					anim.points[pk.key]       = anim.points[keyframe.key];
					anim.points[keyframe.key] = tmp;
					tmp                       = anim.points[pk.tangent_start];
					anim.points[pk.tangent_start] =
					    anim.points[keyframe.tangent_start];
					anim.points[keyframe.tangent_start] = tmp;
					tmp = anim.points[pk.tangent_end];
					anim.points[pk.tangent_end] =
					    anim.points[keyframe.tangent_end];
					anim.points[keyframe.tangent_end] = tmp;
				}
			}
		} else {
			uint32_t other_point = keyframe.tangent_end;
			if (clicked_pt_idx == keyframe.tangent_end)
				other_point = keyframe.tangent_start;

			auto delta = kp - p;
			switch (keyframe.mode) {
			case Keyframe::SYMMETRIC:
				anim.points[other_point] = kp + delta;
				break;
			case Keyframe::LINE: {
				auto old_distance = glm::distance(kp, anim.points[other_point]);
				anim.points[other_point] =
				    kp + glm::normalize(delta) * old_distance;
				break;
			}
			default: break;
			}

			if (clicked_pt_idx == keyframe.tangent_end) {
				p.x = std::max(kp.x, p.x);
			}
			else if (clicked_pt_idx == keyframe.tangent_start){
				p.x = std::min(kp.x, p.x);
			}
		}
	}
	lastMousePos = mousePos;

	//draw tangents
	for (int i = 0; i < anim.keyframes.size(); ++i) {
		const auto &keyframe = anim.keyframes[i];
		auto t_start = anim.points[keyframe.tangent_start];
		auto t_end = anim.points[keyframe.tangent_end];
		auto p = anim.points[keyframe.key];
		drawList->AddLine((transformation * glm::vec3(t_start, 1)).xy(),
							(transformation * glm::vec3(p, 1)).xy(),
							default_color);
		drawList->AddLine((transformation * glm::vec3(p, 1)).xy(),
							(transformation * glm::vec3(t_end, 1)).xy(),
							default_color);
	}

	glm::vec2 localMousePos = (glm::inverse(transformation) * glm::vec3(mousePos, 1)).xy();
	if (localMousePos.x > anim.start() && localMousePos.x < anim.end()) {
		glm::vec2 pOnCurve = glm::vec2(localMousePos.x, anim.eval(localMousePos.x));
		if (ImGui::IsMouseDoubleClicked(0)) {
			anim.insert(pOnCurve);
		}
		drawList->AddCircleFilled(
			(transformation * glm::vec3(pOnCurve, 1)).xy(),
			5,
		    IM_COL32(150, 255, 150, 255));
	}

	for (uint32_t i = 0; i < anim.points.size(); ++i) {
		auto &    p  = anim.points[i];
		glm::vec2 px = (transformation * glm::vec3(p, 1)).xy();
		glm::vec2 delta = mousePos - px;
		bool hovered = glm::length(delta) < 10.f;
		bool is_point_on_spline = (i % 3) == 0;
		int point_size = is_point_on_spline ? 5 : 2;
		if (clicked_pt_idx == ~0u) {
			if (hovered) {
				drawList->AddCircle(px, point_size, yellow);
				drawList->AddText(
				    px + glm::vec2(5, -20),
				    yellow,
				    String().format("(%.1f, %.1f)", p.x, p.y).begin());
				if (ImGui::IsMouseClicked(0)) {
					clicked_pt_idx = i;
				} else if (ImGui::IsMouseClicked(1)) {
					anim.remove(i / 3);
					--i;
				}
			}
			drawList->AddCircleFilled(
			    px,
			    point_size,
			    i == selected_pt_idx ? selected_color : default_color);
		} else if (clicked_pt_idx == i) {
			drawList->AddCircleFilled(px, point_size, yellow);
			if (ImGui::IsMouseReleased(0)) {
				selected_pt_idx = (clicked_pt_idx / 3) * 3 + 1;
				clicked_pt_idx = ~0u;

				if (anim.keyframes.size() > 1 &&
				    abs(anim.end() - anim.start()) > 1.f) {
					min.x = anim.start() - 1;
					max.x = anim.end() + 1;
				}
			}
		} else {
			drawList->AddCircleFilled(px, point_size, grey);
		}
	}

	if (ImGui::IsMouseDoubleClicked(0)) {
			glm::vec2 p =
			    (glm::inverse(transformation) * glm::vec3(mousePos, 1)).xy();
			if (anim.points.empty() || p.x > anim.points.last().x) {
				clicked_pt_idx = anim.keyframes.size() * 3;
				anim.add(p.x, p.y);
			} else if (p.x < anim.points[0].x) {
			    clicked_pt_idx = p.x > anim.points[0].x ? 3 : 0;
			    anim.insert(p);
		    }
	}
}

void plot_2d_spline(Animation &anim, float time, uint32_t segments = 32)
{
	static auto     grey            = IM_COL32(255, 255, 255, 64);
	static auto     padding         = glm::vec2(15);
	static uint32_t selected_pt_idx = ~0u;

	if (ImGui::BeginChild("Data points", ImVec2(300, 0))) {
		if (ImGui::Button("Sharp") && selected_pt_idx < ~0u) {
			const auto &keyframe = anim.keyframes[selected_pt_idx / 3];
			const auto &p = anim.points[keyframe.key];
			anim.points[keyframe.tangent_start] = p;
			anim.points[keyframe.tangent_end] = p;
		}
		ImGui::SameLine();
		if (ImGui::Button("Smooth") && selected_pt_idx < ~0u) {
			size_t keyframe_idx = selected_pt_idx / 3;
			const auto &keyframe = anim.keyframes[keyframe_idx];
			const auto &p = anim.points[keyframe.key];
			if (keyframe_idx > 0) {
				anim.points[keyframe.tangent_start] = p - glm::vec2(.5, 0);
			}

			if (keyframe_idx < anim.keyframes.size() - 1) {
				anim.points[keyframe.tangent_end] = p + glm::vec2(.5, 0);
			}
		}

		static const char * tangent_types[] = {"Free", "Symmetric", "Line"};
		int tangent_type_cnt = 0;
		int current_tangent_type = 0;
		if (selected_pt_idx < ~0u) {
			size_t      keyframe_idx = selected_pt_idx / 3;
			const auto &keyframe     = anim.keyframes[keyframe_idx];
			tangent_type_cnt         = 3;
			current_tangent_type     = keyframe.mode;
		}

		if (ImGui::Combo("Tangent Type",
		                 &current_tangent_type,
		                 tangent_types,
		                 tangent_type_cnt)) {
			size_t keyframe_idx = selected_pt_idx / 3;
			auto &keyframe = anim.keyframes[keyframe_idx];
			keyframe.mode = (Keyframe::TangentMode)current_tangent_type;
		}

		for (uint32_t i = 0; i < anim.points.size(); ++i) {
			ImGui::Text("%.1fs %.1f", anim.points[i].x, anim.points[i].y);
		}
		ImGui::Separator();
		ImGui::TextWrapped(
		    "Shortcuts:\nShift: Snap horizontally\nCtrl: Snap vertically\nM2: "
		    "Delete control point\nDoubleclick M1: Create new control point "
		    "before.");
	}
	ImGui::EndChild();

	ImGui::SameLine(310);
	if (ImGui::BeginChild("Plot", ImVec2(0, 0), true)) {
		auto drawList = ImGui::GetWindowDrawList();

		static glm::vec2 min(0);
		static glm::vec2 max(10);

		auto transformation = pixel_transformation(
		    glm::vec2(ImGui::GetCurrentWindow()->Pos) +
		        glm::vec2(ImGui::GetWindowContentRegionMin()) + padding,
		    glm::vec2(ImGui::GetContentRegionAvail()) - 2.f * padding,
		    min,
		    max);

		//axis
		drawList->AddLine((transformation * glm::vec3(min.x, 0, 1)).xy(),
		                  (transformation * glm::vec3(max.x, 0, 1)).xy(),
		                  grey);
		drawList->AddLine((transformation * glm::vec3(0, min.y, 1)).xy(),
		                  (transformation * glm::vec3(0, max.y, 1)).xy(),
		                  grey);

		/// Labels along both axes
		for (int dim = 0; dim < 2; ++dim) {
			glm::vec2 t_val = min;
			t_val[dim]      = glm::round(t_val[dim]);
			glm::vec2 t_px;
			do {
				t_px = (transformation * glm::vec3(t_val, 1)).xy();
				drawList->AddCircleFilled(t_px, 2, grey);
				t_px.y +=
				    20.f *
				    (dim - 1.f);  // Offset y to ensure visibility of labels
				drawList->AddText(
				    t_px, grey, String().format("%.1f", t_val[dim]).begin());
				++t_val[dim];
			} while (t_val[dim] < max[dim]);
		}

		for (uint32_t i = 0;
		     !anim.keyframes.empty() && i < (anim.keyframes.size() - 1);
		     ++i) {
			const Keyframe &k  = anim.keyframes[i];
			const Keyframe &nk = anim.keyframes[i + 1];
			Curve c;
			c.p0 = anim.points[k.key];
			c.p1 = anim.points[k.tangent_end];
			c.p2 = anim.points[nk.tangent_start];
			c.p3 = anim.points[nk.key];

			draw_bezier_segment(transformation, c, IM_COL32_WHITE, segments);
		}

		draw_control_points(anim, transformation, selected_pt_idx, min, max);

		float relative_time = anim.relative_t(time);
		drawList->AddLine(
		    (transformation * glm::vec3(anim.start() + relative_time, 0, 1)).xy(),
		    (transformation * glm::vec3(anim.start() + relative_time, max.y, 1))
		        .xy(),
		    IM_COL32(200, 255, 200, 255));
	}
	ImGui::EndChild();
}

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
	app.windows.add("Animation");
}

void track_selector(const AnimationData &animations, uint32_t *selected_spline)
{
	ImGui::PushItemWidth(300);
	ImGui::PushID("TrackSelector");
	if (ImGui::BeginCombo("", animations[*selected_spline].name.begin())) {
		for (uint32_t i = 0; i < animations.size(); ++i) {
			const auto &anim = animations[i];
			if (ImGui::Selectable(anim.name.begin(), *selected_spline == i)) {
				*selected_spline = i;
			}
		}
		ImGui::EndCombo();
	}
	ImGui::PopID();
	ImGui::PopItemWidth();
}

void animate(const Animation &anim, float t, float *value)
{
	if (anim.keyframes.size() > 1) *value = anim.eval(t);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	auto &experiment = app.experiments.get("spline_animation");
	if (experiment.settings.empty()) {
		experiment.settings.add(AnimationData());
	}

	auto &animationData = cast<AnimationData>(experiment.settings[0]);

	static float time = 0;
	static uint32_t selected_spline = 0;
	if (ImGui::Begin("Animation")) {
		static String name;
		if (ImGui::InputText("Curve Name", name.begin(), name.capacity())) {
			name.updateSize();
		}
		ImGui::SameLine();
		if (ImGui::Button("Add Curve")) {
			Animation anim;
			anim.name = name;
			name = "";
			animationData.add(anim);
		}
		if (!animationData.empty()) {
			track_selector(animationData, &selected_spline);
			plot_2d_spline(animationData[selected_spline], time);
		}
	}

	static float testvalue = 0;
	ImGui::Text("Test Animation: %f", testvalue);
	if (!animationData.empty()) {
		animate(animationData[selected_spline], time, &testvalue);
	}

	ImGui::End();

	time += delta;
}
}
