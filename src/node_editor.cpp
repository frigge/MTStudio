#include "vec.h"
#include "hash.h"
#include "node_editor.h"

ImVec2 graphWindowPos_;
constexpr Vec2f nodeSize{24, 24};
constexpr Vec2f outerNodeSize{48, 48};
constexpr Vec2f nodeOffset{8, 0};
int selectedNode = ~0u;

struct Rect
{
	Vec2f tl;
	Vec2f br;
};

hashmap<String, uint32_t> nodeMap;
Array<Vec2f>              nodePositions;

Rect get_inner_node_rect(int i)
{
	auto      pos = nodePositions[i];
	Vec2f tl  = pos - nodeSize * 0.5f;
	auto      br  = tl + nodeSize;
	return {tl, br};
}

Rect get_outer_node_rect(int i)
{
	auto      pos = nodePositions[i];
	Vec2f tl  = pos - outerNodeSize * 0.5f;
	auto      br  = tl + outerNodeSize;
	return {tl, br};
}

Vec2f get_graph_cursor_pos()
{
	ImGuiIO &io = ImGui::GetIO();
	Vec2f cursor = io.MousePos;
	cursor -= Vec2f(graphWindowPos_);
	return cursor;
}

bool inside_rect(Rect rect, Vec2f pos)
{
	if (pos.x > rect.tl.x && pos.x < rect.br.x && pos.y > rect.tl.y &&
		pos.y < rect.br.y)
		return true;
	return false;
}

bool inside_node(int i, Vec2f pos)
{
	auto rect = get_outer_node_rect(i);
	return inside_rect(rect, pos);
}

bool is_node_hovered(int i)
{
	return inside_node(i, get_graph_cursor_pos());
}

void draw_node(int i, const char *name, uint32_t color)
{
	bool hovered = is_node_hovered(i);
	bool clicked = selectedNode == i;

	auto *drawlist = ImGui::GetWindowDrawList();

	if (clicked) {
		color = color << 1;
	}
	if (hovered) color += 1;

	auto outerNodeRect = get_outer_node_rect(i);
	drawlist->AddRectFilled(outerNodeRect.tl + graphWindowPos_ - nodeOffset,
							outerNodeRect.br + graphWindowPos_ - nodeOffset,
							color);
	drawlist->AddText(outerNodeRect.tl,
						IM_COL32(255, 255, 255, 255),
						name);
}

void draw_nodes(RenderGraph::Graph &graph)
{
	// for (uint32_t i = 0; i < graph.bufferNodes.size(); ++i) {
	// 	draw_node(i, graph.bufferNodes[i].name.begin());
	// }
	// for (uint32_t i = 0; i < graph.imageNodes.size(); ++i) {
	// 	draw_node(i, graph.imageNodes[i].name.begin());
	// }
	for (uint32_t i = 0; i < graph.renderPassNodes.size(); ++i) {
		draw_node(i,
		          graph.renderPassNodes[i].name.begin(),
		          IM_COL32(200, 150, 150, 255));
		const auto &rpNode = graph.renderPassNodes[i];
		for (uint32_t pIdx : rpNode.pipelines) {
			draw_node(graph.renderPassNodes.size() + i,
			          graph.pipelineNodes[pIdx].name.begin(),
			          IM_COL32(150, 200, 200, 255));
		}
	}
}

void layout_nodes(const RenderGraph::Graph &graph)
{
	constexpr float columnwidth = outerNodeSize.x + 30;

	for (uint32_t i = 0; i < graph.queues.size(); ++i) {
		const auto &queue = graph.queues[i];
		for (uint32_t j = 0; j < queue.queue.size(); ++j) {
			const auto &rpNode = graph.renderPassNodes[j];
			nodeMap.insert(rpNode.name, nodePositions.size());
			nodePositions.add(
			    {100 + (columnwidth * 2) * i, 200 + (outerNodeSize.y + 30) * j});
			for (uint32_t k = 0; k < rpNode.pipelines.size(); ++k) {
				cosnt auto &pipeNode = graph.pipelineNodes[rpNode.pipelines[k]];
				nodeMap.insert(rpNode.name, nodePositions.size());
				nodePositions.add({100 + (columnwidth * 2 + columnwidth) * i,
				                   200 + (outerNodeSize.y + 30) * j});
			}
		}
	}
}

void draw_node_graph(App &app, RenderGraph::Graph &graph,  Renderer &renderer)
{
	if (nodePositions.empty()) {
		layout_nodes(graph);
	}
	ImGui::Begin("RenderGraph");
	graphWindowPos_ = ImGui::GetWindowPos();

	static bool was_pressed = false;
	static bool dragging = false;
	bool was_dragging = dragging;
	bool mouseDown = ImGui::IsMouseDown(0);
	bool pressed = !was_pressed && mouseDown;
	bool released = was_pressed && !mouseDown;
	static Vec2f mousePressStart;

	Vec2f dragDelta{0};
	if (pressed) {
		mousePressStart = get_graph_cursor_pos();
	}

	Vec2f delta = get_graph_cursor_pos() - mousePressStart;
	if (released) {
		was_dragging = false;
		delta = Vec2f{0, 0};
	}

	if (mouseDown && !dragging) {
		dragging = !pressed && mouseDown && dot(delta, delta) > 4;
	}
	if (dragging) {
		dragDelta = delta;
	}

	draw_nodes(graph);
	// //gotta make sure that nodes are drawn above all links
	// for (int i = 0; i < app->root.nodes.size(); ++i) {
	// 	drawLinks(i);
	// }

	// int hoveredSocket{-1};
	// if (pressed && ImGui::IsWindowHovered()) selectedNode = -1;
	// 	if (pressed) {
	// 		if (isNodeHovered(i)) {
	// 			selectedSocket = -1;
	// 			selectedNode   = i;
	// 		} else if (isSocketHovered(i)) {
	// 			selectedSocket = i;
	// 		}
	// 	} else {
	// 		if (isSocketHovered(i))
	// 			hoveredSocket = i;
	// 	}

	// if (selectedNode >= 0 && mouseState.dragging) {
	// 	moveNode(selectedNode, dragDelta);
	// }

	ImGui::End();
}


// void moveNode(int i, Vec2f dragDelta)
// {
// 	dragDelta = Vec2f(Vec2i(dragDelta / outerNodeSize)) * outerNodeSize;
// 	auto npos = nodePositions[i] + dragDelta;
// 	auto diff = abs(npos - nodePositions[i]);
// 	if (diff.x > 0.f) {
// 		nodePositions[i].x = npos.x;
// 		mouseState.mousePressStart.x = getGraphCursorPos().x;
// 	}
// 	if (diff.y > 0.f) {
// 		nodePositions[i].y = npos.y;
// 		mouseState.mousePressStart.y = getGraphCursorPos().y;
// 	}
// }

// void drawLink(int i, int connection)
// {
// 	if (connection < 0) return;
// 	Vec2f start = nodePositions[i] + graphWindowPos_;
// 	Vec2f end = nodePositions[connection] + graphWindowPos_;

// 	auto *drawlist = ImGui::GetWindowDrawList();
// 	drawlist->AddLine(start, end, IM_COL32(255, 255, 255, 150), 3.f);
// }

// void drawSocket(int i)
// {
// 	auto *drawlist = ImGui::GetWindowDrawList();
// 	auto outerNodeRect = getOuterNodeRect(i);
// 	uint32_t type_color = app->root.nodes[i].output.type.hash();
// 	if (!isSocketHovered(i)) {
// 		type_color >>= 1;
// 	}

// 	drawlist->AddRectFilled(outerNodeRect.tl + graphWindowPos_,
// 							outerNodeRect.br + graphWindowPos_,
// 							type_color,
// 							2.f);
// }

// void drawLinks(int i)
// {
// 	for (const auto &input : app->root.nodes[i].inputs) {
// 		drawLink(i, input.connection);
// 	}
// }

// Vec2f getGraphCursorPos()
// {
// 	ImGuiIO &io = ImGui::GetIO();
// 	Vec2f cursor = io.MousePos;
// 	cursor -= Vec2f(graphWindowPos_);
// 	return cursor;
// }

// bool isSocketHovered(int i)
// {
// 	auto pos = getGraphCursorPos();
// 	return insideRect(getOuterNodeRect(i), pos) && !insideRect(getInnerNodeRect(i), pos);
// }

// Vec2f getSnapCursorPosition()
// {
// 	return Vec2f(Vec2i(getGraphCursorPos() / outerNodeSize)) *
// 				outerNodeSize +
// 			outerNodeSize * 0.5f;
// }
