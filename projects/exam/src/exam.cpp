#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"
#include <chrono>
#include <thread>

#include "vec.h"
#include "rect.h"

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
	app.windows.add("Exam");
}

glm::mat3 get_xform()
{
	glm::mat3 ret(1);
	Rect rect = Rect{
	    ImGui::GetCurrentWindow()->Pos + ImGui::GetWindowContentRegionMin(),
	    ImGui::GetCurrentWindow()->Pos + ImGui::GetWindowContentRegionMax()};
	Vec2f viewportScale = (rect.br - rect.tl);
	float aspect = viewportScale.x / viewportScale.y;
	if (viewportScale.x > viewportScale.y) {
		viewportScale.x *= 1.f/aspect;
	}
	else {
		viewportScale.y *= aspect;
	}
	ret[0]          = glm::vec3(viewportScale.x, 0, 0);
	ret[1]          = glm::vec3(0, viewportScale.y, 0);
	ret[2]          = glm::vec3(rect.tl.x, rect.tl.y, 1);
	return ret;
}

	void draw_grid(glm::mat3 xform, glm::vec2 center, glm::ivec2 size, bool draw_labels = true)
{
	auto  col      = IM_COL32(230, 230, 230, 255);
	auto *drawList = ImGui::GetWindowDrawList();
	drawList->AddRectFilled((xform * glm::vec3(0, 0, 1)).xy(),
	                        (xform * glm::vec3(size, 1)).xy(),
	                        IM_COL32(255, 255, 255, 255));

	for (int i = 1; i < size.x; ++i) {
		drawList->AddLine((xform * glm::vec3(i, 0, 1)).xy(),
		                  (xform * glm::vec3(i, size.y, 1)).xy(),
		                  col,
		                  1.f);
	}
	for (int i = 1; i < size.y; ++i) {
		drawList->AddLine((xform * glm::vec3(0, i, 1)).xy(),
		                  (xform * glm::vec3(size.x, i, 1)).xy(),
		                  col,
		                  1.f);
	}

	drawList->AddLine((xform * glm::vec3(0, center.y, 1)).xy(),
	                  (xform * glm::vec3(size.x, center.y, 1)).xy(),
	                  IM_COL32(100, 100, 100, 255),
	                  1.f);

	drawList->AddLine((xform * glm::vec3(center.x, 0, 1)).xy(),
	                  (xform * glm::vec3(center.x, size.y, 1)).xy(),
	                  IM_COL32(100, 100, 100, 255),
	                  1.f);

	float margin = .1f;

	if (!draw_labels) return;
	for (int i = 1; i < size.x; ++i) {
		drawList->AddText((xform * (glm::vec3(i, center.y, 1) - glm::vec3(-margin, margin, 0))).xy(),
		                  IM_COL32(100, 100, 100, 255),
		                  String().format("%i", int(i - center.x)).begin());
	}

	for (int i = 1; i < size.y; ++i) {
		drawList->AddText((xform * (glm::vec3(center.x, i, 1) - glm::vec3(margin, 0, 0))).xy(),
		                  IM_COL32(100, 100, 100, 255),
		                  String().format("%i", int(i - center.y)).begin());
	}

}

void draw_points(glm::mat3 xform, const Array<glm::vec2> &points, ImU32 col)
{
	auto *drawList = ImGui::GetWindowDrawList();
	for (const auto &p : points) {
		drawList->AddCircleFilled((xform * glm::vec3(p, 1)).xy(), 4, col);
	}
}

void draw_shape(const char *            label,
                glm::mat3               xform,
                const Array<glm::vec2> &points,
                ImU32                   col = IM_COL32(0, 0, 0, 255))
{
	if (col == (255 << IM_COL32_A_SHIFT)) {
		col = col | uint32_t(frg_hash::hash<const char*>::compute_hash(label) * 0.2);
	}
	draw_points(xform, points, col);

	auto *drawList = ImGui::GetWindowDrawList();

	drawList->PathClear();
	glm::vec2 start = (xform * glm::vec3(points[0], 1)).xy();
	glm::vec2 a = start;
	Rect rect = {{a.x, a.y}, {a.x, a.y}};
	for (int i = 1; i < points.size(); ++i) {
		glm::vec2 b = (xform * glm::vec3(points[i], 1)).xy();
		rect.tl.x = std::min(b.x, rect.tl.x);
		rect.tl.y = std::min(b.y, rect.tl.y);
		rect.br.x = std::max(b.x, rect.br.x);
		rect.br.y = std::max(b.y, rect.br.y);
		drawList->AddLine(a, b, col, 1.f);
		a = b;
	}
	drawList->AddLine(a, start, col, 1.f);
	drawList->PathStroke(col, true, 1);

	drawList->AddText(glm::vec2(rect.tl.x + 4, rect.tl.y - 20), col, label);
}

glm::mat3 rotate(float angle)
{
	float sinangle = sin(angle);
	float cosangle = cos(angle);
	return glm::mat3(glm::vec3(cosangle, sinangle, 0),
	                 glm::vec3(-sinangle, cosangle, 0),
	                 glm::vec3(0, 0, 1));
}

glm::mat3 scale(glm::vec2 x)
{
	return glm::mat3(
	    glm::vec3(x.x, 0, 0), glm::vec3(0, x.y, 0), glm::vec3(0, 0, 1));
}

glm::mat3 translate(glm::vec2 x)
{
	return glm::mat3(glm::vec3(1, 0, 0), glm::vec3(0, 1, 0), glm::vec3(x, 1));
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	if (ImGui::Begin("Exam")) {
		ImGui::BeginChild("Exam");
		if (ImGui::CollapsingHeader("Transformations")) {

			ImGui::PushID("Grid");
			ImGui::BeginChild("Grid", ImVec2(0, 0), true);

			auto screen_xform = get_xform();
			int nx = 10;
			int ny = 10;
			glm::mat3 grid_xform(glm::vec3(1.f / nx, 0, 0),
			                     glm::vec3(0, -1.f / ny, 0),
			                     glm::vec3(0, 1, 1));
			glm::mat3 center(1);
			center[2] = glm::vec3(3, 3, 1);
			draw_grid(screen_xform * grid_xform, center[2].xy(), glm::ivec2(nx, ny));
			screen_xform = screen_xform * grid_xform * center;

			Array<glm::vec2> points;
			points.add({0, 0});
			points.add({1, 1});
			points.add({0, 1});
			//assume screen_xform is a mat3
			draw_shape("original", screen_xform, points, IM_COL32(0, 0, 0, 255));

			char label[] = "a)";

			draw_shape(label,
			           screen_xform * translate({0, 2}) * rotate(PI * 0.5f),
			           points);

			++label[0];

			draw_shape(
			    label,
			    screen_xform * translate({1, 0}) * scale({2, 2}) * rotate(-PI),
			    points);

			++label[0];

			draw_shape(
			    label,
			    screen_xform * scale({2, 1}) * translate({2, 0}) * rotate(PI),
			    points);

			++label[0];

			draw_shape(
			    label,
			    screen_xform * scale({2, 1}) * translate({2, 1}) * rotate(PI * 0.5) * scale({1.5, 1.0}),
			    points);

			++label[0];

			draw_shape(
			    label,
			    screen_xform * translate({2, -1}) * scale({-2, 1}) * rotate(PI),
			    points);

			++label[0];

			draw_shape(
			    label,
			    screen_xform * scale({2, 1}) * translate({2, 2}) * rotate(PI * 0.5) * scale({1.5, 1.0}),
			    points);

			++label[0];

			ImGui::EndChild();
			ImGui::PopID();
		}

		if (ImGui::CollapsingHeader("Textures")) {
			ImGui::PushID("Textures");
			ImGui::BeginChild("Grid", ImVec2(0, 0), true);
			auto screen_xform = get_xform();
			int nx = 8;
			int ny = 8;
			glm::mat3 grid_xform(glm::vec3(1.f / nx, 0, 0),
			                     glm::vec3(0, -1.f / ny, 0),
			                     glm::vec3(0, 1, 1));
			glm::mat3 center(1);
			center[2] = glm::vec3(1, 1, 1);
			draw_grid(screen_xform * grid_xform, center[2].xy(), glm::ivec2(nx, ny), false);
			screen_xform = screen_xform * grid_xform * center;

			auto *drawList = ImGui::GetWindowDrawList();
			drawList->AddRectFilled((screen_xform * glm::vec3(0, 0, 1)).xy(),
			                        (screen_xform * glm::vec3(1, 1, 1)).xy(),
			                        IM_COL32(255, 0, 0, 100));
			drawList->AddText((screen_xform * glm::vec3(0.5, 0.5, 1)).xy(), IM_COL32(0, 0, 0, 255), "R");

			// drawList->AddCircleFilled((screen_xform * glm::vec3(1)).xy(),
			// 						  4.f, IM_COL32(255, 0, 0, 255));
			// drawList->AddCircleFilled((screen_xform * glm::vec3(2, 2, 1)).xy(),
			// 						  4.f, IM_COL32(255, 0, 0, 255));
			ImGui::EndChild();
			ImGui::PopID();
		}
		ImGui::EndChild();
	}
	ImGui::End();
	using namespace std::chrono_literals;

	// this shouldnt consume so much cpu time ...
	std::this_thread::sleep_for(30ms);
}
}
