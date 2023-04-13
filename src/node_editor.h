#pragma once

#include "scene_config.h"
#include "rendergraph.h"
#include "vec.h"
#include "rect.h"

union Color {
	uint32_t col_int;
	struct {
		uint8_t r, g, b, a;
	};
};

struct Link
{
	uint32_t start;
	uint32_t end;
	Color color{~0u};
};

struct Node
{
	String name;
	Rect   rect;
	Color  color;
	bool   enabled;
	bool   active;
	bool   is_overlay_node;
};

struct GraphView
{
	hashmap<uint32_t, Array<uint32_t>> linkMap;
	Array<Node>                        nodes;
	Array<Link>                        links;
	Rect                               view;
	Rect                               bounding_rect;
	const Vec2f                        nodeSize{24};
	const Vec2f                        outerNodeSize{128, 64};
	float                              scale{1};
	int                                selectedNode = ~0u;
	bool                               initialized{false};
	bool                               any_node_hovered = false;
};

Vec2f screen_to_graph_coords(Vec2f pos, const Rect &view);
Vec2f graph_to_screen_coords(Vec2f pos, const Rect &view);
Rect  graph_to_screen_coords(const Rect &r, const Rect &view);
Vec2f get_graph_cursor_pos(const Rect &view);
bool  inside_rect(Rect rect, Vec2f pos);
void  reset_view(const Rect &bounding_rect, Rect &view);
void  handle_mouse(Rect &view);

void draw_node_graph(App &app, RenderGraph::Graph &graph,  Renderer &renderer);
