#include "glm_include.h"
#include "rendergraph.h"

#include "rect.h"
#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct Settings
{
	size_t size = 0;
	Array<Vec2f>  starting_field;
	Array<Vec2f>  level1;
	Array<Vec2f>  level2;
	Array<Vec2f>  level3;
	Array<Vec2f>  level4;
	Array<Vec2f>  receiver_field;
	float test = 1.f;
};

union Color {
	uint32_t col_int;
	struct {
		uint8_t r, g, b, a;
	};
};

bool inside_rect(Rect rect, Vec2f pos)
{
	if (pos.x > rect.tl.x && pos.x < rect.br.x && pos.y > rect.tl.y &&
		pos.y < rect.br.y)
		return true;
	return false;
}

Vec2f cx_mul(Vec2f cx_a, Vec2f cx_b)
{
	return Vec2f(cx_a.x * cx_b.x - cx_a.y * cx_b.y,
	             cx_a.x * cx_b.y + cx_b.x * cx_a.y);
}

Vec2f cx_exp(float x)
{
	return Vec2f(cos(x), sin(x));
}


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
	app.windows.list.clear();
	app.windows.set = hashmap<String, uint32_t>();
	app.windows.add("Playground");
}

void draw_arrow(Vec2f pos, Vec2f cx)
{
	auto *drawList = ImGui::GetWindowDrawList();
	float scale = 32.f;
	drawList->AddLine(pos, pos + cx * scale, IM_COL32(255, 0, 0, 255));
}

void draw_pixel(const Rect &pixel_rect, Vec2f cursor_pos, Vec2f &cx_value)
{
	auto *drawList = ImGui::GetWindowDrawList();
	bool highlighted = inside_rect(pixel_rect, cursor_pos);

	if (highlighted && ImGui::IsMouseClicked(0))
	{
		cx_value.x = 1.f - cx_value.x;
	}

	float value = dot(cx_value, cx_value);

	value = std::min(.8f, std::max(.2f, value));
	Color node_color;
	node_color.col_int = IM_COL32(value * 255, value * 255, value * 255, 255);
	if (highlighted) {
		node_color.r *= 0.5;
		node_color.g = std::min(255, int(node_color.g * 1.5));
		node_color.b = std::min(255, int(node_color.g * 1.5));
	}
	drawList->AddRectFilled(pixel_rect.tl, pixel_rect.br, node_color.col_int);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	auto &experiment = app.experiments[app.experimentMap["cx_vis"]];
	if (experiment.settings.empty()) {
		experiment.settings.add(Settings{});
	}

	if (cast<Settings>(experiment.settings[0]).size != sizeof(Settings)) {
		experiment.settings[0] = Settings{sizeof(Settings)};
	}

	auto &settings = cast<Settings>(experiment.settings[0]);
	if (settings.starting_field.empty()
		|| settings.receiver_field.empty()
		|| settings.level1.empty()
		|| settings.level2.empty()
		|| settings.level3.empty()
		|| settings.level4.empty()) {
		settings.starting_field.resize(16);
		settings.receiver_field.resize(16);
		settings.level1.resize(8);
		settings.level2.resize(4);
		settings.level3.resize(2);
		settings.level4.resize(1);
	}

	ImGui::Begin("Properties");
	if (ImGui::CollapsingHeader("Test")) {
	}
	ImGui::End();
	ImGui::Begin("Playground");
	auto *drawList = ImGui::GetWindowDrawList();
	Rect rect;
	rect.tl = ImGui::GetWindowPos();
	rect.br = rect.tl + ImGui::GetWindowSize();

	Vec2f corner_padding = rect.tl + Vec2f(20, 100);
	Rect pixel_rect;
	pixel_rect.tl = corner_padding;
	pixel_rect.br = pixel_rect.tl + Vec2f(64, 5);

	auto cursor_pos = ImGui::GetMousePos();
	ImGui::Text("cursor_pos: (%f, %f)", cursor_pos.x, cursor_pos.y);
	ImGui::Text("first rect is at: {(%f, %f), (%f, %f)}",
	            pixel_rect.tl.x,
	            pixel_rect.tl.y,
	            pixel_rect.br.x,
	            pixel_rect.br.y);

	auto pos = pixel_rect.center();
	for (auto &cx : settings.starting_field) {
		draw_pixel(pixel_rect, cursor_pos, cx);
		pixel_rect += Vec2f(pixel_rect.size().x + 8.f, 0);
	}
	draw_arrow(
	    cursor_pos,
	    cx_mul(settings.starting_field[0], cx_exp(len(cursor_pos - pos))));

	static const float circle_radius = 5.f;
	Vec2f circlePos = corner_padding + Vec2f(pixel_rect.size().x * 0.5f,
	                                         pixel_rect.size().y + circle_radius + 0.5f);
	drawList->AddCircleFilled(
	    circlePos, circle_radius, IM_COL32(255, 0, 0, 255));

	Rect receiver_rect = {Vec2f(0), pixel_rect.size()};
	// receiver_rect.br.x = 64 * 16 + 8 * 16;
	// receiver_rect.br.y = 5.f;

	receiver_rect +=
	    Vec2f(corner_padding.x,
	          rect.br.y - corner_padding.y - receiver_rect.size().y);

	// drawList->AddRectFilled(
	// 	receiver_rect.tl, receiver_rect.br, IM_COL32(240, 240, 240, 255));

	for (int i = 0; i < 16; ++i) {
		Vec2f cx(1.f, 0);
		draw_pixel(receiver_rect, cursor_pos, cx);
		receiver_rect += Vec2f(receiver_rect.size().x + 8.f, 0);
	}
	
	ImGui::End();

	// ImGui::Begin("Debug");
	// ImGui::Text("cursor_pos: (%f, %f)", cursor_pos.x, cursor_pos.y);
	// ImGui::End();
}
}
