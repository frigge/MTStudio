#include "vec.h"
#include "hash.h"
#include "node_editor.h"

struct Rect
{
	Vec2f tl;
	Vec2f br;
	Rect  operator*(Vec2f scale) { return {tl * scale, br * scale}; }
	Rect  operator/(Vec2f scale) { return {tl / scale, br / scale}; }
	Rect  operator-(Vec2f offset) { return {tl - offset, br - offset}; }
	Rect  operator+(Vec2f offset) { return {tl + offset, br + offset}; }

	Rect &operator*=(Vec2f scale)
	{
		*this = *this * scale;
		return *this;
	}

	Rect &operator/=(Vec2f scale)
	{
		*this = *this / scale;
		return *this;
	}

	Rect &operator+=(Vec2f offset)
	{
		*this = *this + offset;
		return *this;
	}

	Rect &operator-=(Vec2f offset)
	{
		*this = *this - offset;
		return *this;
	}
};

struct RenderGraphView
{
	static constexpr Vec2f    nodeSize{24, 24};
	static constexpr Vec2f    outerNodeSize{48, 48};
	static constexpr Vec2f    viewOffset{8, 0};
	int                       selectedNode = ~0u;
	hashmap<String, uint32_t> nodeMap;
	Array<Vec2f>              nodePositions;
	Rect                      view;
	Vec2f                     window_size;
	bool                      initialized{false};
} renderGraphView;

Rect get_inner_node_rect(int i)
{
	auto  pos = renderGraphView.nodePositions[i];
	Vec2f tl  = pos - renderGraphView.nodeSize * 0.5f;
	auto  br  = tl + renderGraphView.nodeSize;
	return {tl, br};
}

Rect get_outer_node_rect(int i)
{
	auto  pos = renderGraphView.nodePositions[i];
	Vec2f tl  = pos - renderGraphView.outerNodeSize * 0.5f;
	auto  br  = tl + renderGraphView.outerNodeSize;
	return {tl, br};
}

Vec2f get_view_scale()
{
	Vec2f windowSize = ImGui::GetWindowSize();
	Vec2f viewSize   = renderGraphView.view.br - renderGraphView.view.tl;
	return viewSize / windowSize;
}

Vec2f get_graph_cursor_pos()
{
	ImGuiIO &io     = ImGui::GetIO();
	Vec2f    cursor = io.MousePos;

	cursor -= Vec2f(renderGraphView.view.tl);
	cursor /= get_view_scale();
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

void draw_node(int i, const char *name, uint32_t color, bool enabled)
{
	bool hovered = is_node_hovered(i);
	bool clicked = renderGraphView.selectedNode == i;

	auto *drawlist = ImGui::GetWindowDrawList();
	Vec2f scale    = get_view_scale();

	if (clicked) {
		color = color << 1;
	}
	if (hovered) color += 1;

	auto outerNodeRect = get_outer_node_rect(i);

	Rect drawRect = outerNodeRect / scale;

	drawRect.tl -= renderGraphView.view.tl;
	drawRect.br -= renderGraphView.view.tl;
	drawRect.tl -= renderGraphView.viewOffset;
	drawRect.br -= renderGraphView.viewOffset;

	union Color {
		uint32_t col_int;
		struct {
			uint8_t r, g, b, a;
		};
	} col {color};

	if (!enabled) col.a = 150;
	drawlist->AddRectFilled(drawRect.tl, drawRect.br, col.col_int);
	drawlist->AddText(drawRect.tl, IM_COL32(255, 255, 255, enabled ? 255 : 150), name);
}

void draw_nodes(RenderGraph::Graph &graph, Renderer &renderer)
{
	// for (uint32_t i = 0; i < graph.bufferNodes.size(); ++i) {
	// 	draw_node(i, graph.bufferNodes[i].name.begin());
	// }
	// for (uint32_t i = 0; i < graph.imageNodes.size(); ++i) {
	// 	draw_node(i, graph.imageNodes[i].name.begin());
	// }
	for (uint32_t i = 0; i < graph.renderPassNodes.size(); ++i) {
		auto &pass = renderer.passes[i];
		draw_node(i,
		          graph.renderPassNodes[i].name.begin(),
		          IM_COL32(200, 150, 150, 255), pass.enabled);
		// const auto &rpNode = graph.renderPassNodes[i];
		// for (uint32_t pIdx : rpNode.pipelines) {
		// 	draw_node(graph.renderPassNodes.size() + i,
		// 	          graph.pipelineNodes[pIdx].name.begin(),
		// 	          IM_COL32(150, 200, 200, 255));
		// }
	}
}

void draw_overview()
{
	auto *drawlist = ImGui::GetWindowDrawList();
	Vec2f window_size = ImGui::GetWindowSize();

	float aspect = window_size.x / window_size.y;
	Rect  windowRect{window_size - Vec2f{100 * aspect, 100} - Vec2f{10, 10},
                    window_size - Vec2f{10, 10}};
	Rect  viewRect = renderGraphView.view;
	viewRect -= ImGui::GetWindowPos();
	viewRect /= window_size;
	viewRect *= Vec2f{90, 90};
	viewRect += window_size - Vec2f{100 * aspect, 100} - Vec2f{10, 10};

	drawlist->AddRectFilled(windowRect.tl, windowRect.br, IM_COL32(50, 50, 50, 255));
	drawlist->AddRectFilled(viewRect.tl, viewRect.br, IM_COL32(100, 100, 100, 150));
}

void layout_nodes(const RenderGraph::Graph &graph)
{
	constexpr float columnwidth = renderGraphView.outerNodeSize.x + 30;

	for (uint32_t i = 0; i < graph.queues.size(); ++i) {
		const auto &queue = graph.queues[i];
		for (uint32_t j = 0; j < queue.queue.size(); ++j) {
			const auto &rpNode = graph.renderPassNodes[j];
			renderGraphView.nodeMap.insert(rpNode.name, renderGraphView.nodePositions.size());
			renderGraphView.nodePositions.add(
			    {100 + (columnwidth * 2) * i, 200 + (renderGraphView.outerNodeSize.y + 30) * j});
			// for (uint32_t k = 0; k < rpNode.pipelines.size(); ++k) {
			// 	const auto &pipeNode = graph.pipelineNodes[rpNode.pipelines[k]];
			// 	renderGraphView.nodeMap.insert(rpNode.name, renderGraphView.nodePositions.size());
			// 	renderGraphView.nodePositions.add({100 + (columnwidth * 2 + columnwidth) * i,
			// 	                   200 + (renderGraphView.outerNodeSize.y + 30) * j});
			// }
		}
	}
}

void draw_node_graph(App &app, RenderGraph::Graph &graph,  Renderer &renderer)
{
	if (renderGraphView.nodePositions.empty()) {
		layout_nodes(graph);
	}
	ImGui::Begin("RenderGraph");

	if (!renderGraphView.initialized) {
		renderGraphView.initialized = true;
		renderGraphView.window_size = ImGui::GetWindowSize();
		renderGraphView.view        = {ImGui::GetWindowPos(),
                                ImGui::GetWindowPos() + ImGui::GetWindowSize()};
	}

	// if (renderGraphView.window_size != ImGui::GetWindowSize()) {
	Vec2f scale = ImGui::GetWindowSize() / renderGraphView.window_size;
	renderGraphView.view.br *= scale;
	renderGraphView.window_size = ImGui::GetWindowSize();
	// }

	static bool was_pressed = false;
	static bool dragging = false;
	bool was_dragging = dragging;
	bool mouseDown = ImGui::IsMouseDown(0);
	bool pressed = !was_pressed && mouseDown;
	bool released = was_pressed && !mouseDown;
	static Vec2f mousePressStart;

	Vec2f dragDelta{0};
	if (pressed) {
		was_pressed = true;
		mousePressStart = ImGui::GetMousePos();
	}

	Vec2f delta = ImGui::GetMousePos() - mousePressStart;
	if (released) {
		was_pressed = false;
		was_dragging = false;
		dragging = false;
		delta = Vec2f{0, 0};
	}

	if (mouseDown && !dragging) {
		dragging = !pressed && mouseDown && dot(delta, delta) > 4;
	}
	if (dragging) {
		dragDelta = delta;
		mousePressStart = ImGui::GetMousePos();
	}

	ImGuiIO &io = ImGui::GetIO();
	if (io.MouseWheel != 0) {
		//get mouse pos relative to view
		Vec2f view_scale = get_view_scale();
		Vec2f window_size = ImGui::GetWindowSize();
		// Vec2f mpos = get_graph_cursor_pos();
		Vec2f mpos{0.5f, 0.5f};

		Rect view{Vec2f{0, 0} -mpos, Vec2f{1.f, 1.f} - mpos};
		//scale view
		static constexpr float scale_speed = 1.1f;
		if (io.MouseWheel > 0) {
			view.tl *= io.MouseWheel * scale_speed;
			view.br *= io.MouseWheel * scale_speed;
		}
		else {
			view.tl /= abs(io.MouseWheel) * scale_speed;
			view.br /= abs(io.MouseWheel) * scale_speed;
		}
		//transform view back
		view.tl += mpos;
		view.br += mpos;
		view.tl *= view_scale * window_size;
		view.br *= view_scale * window_size;
		view.tl += renderGraphView.view.tl;
		view.br += renderGraphView.view.tl;
		renderGraphView.view.tl = view.tl;
		renderGraphView.view.br = view.br;
	}


	renderGraphView.view.tl -= dragDelta;
	renderGraphView.view.br -= dragDelta;

	draw_nodes(graph, renderer);
	draw_overview();
	// //gotta make sure that nodes are drawn above all links
	// for (int i = 0; i < app->root.nodes.size(); ++i) {
	// 	drawLinks(i);
	// }

	// int hoveredSocket{-1};
	// if (pressed && ImGui::IsWindowHovered()) renderGraphView.selectedNode = -1;
	// 	if (pressed) {
	// 		if (isNodeHovered(i)) {
	// 			selectedSocket = -1;
	// 			renderGraphView.selectedNode   = i;
	// 		} else if (isSocketHovered(i)) {
	// 			selectedSocket = i;
	// 		}
	// 	} else {
	// 		if (isSocketHovered(i))
	// 			hoveredSocket = i;
	// 	}

	// if (renderGraphView.selectedNode >= 0 && mouseState.dragging) {
	// 	moveNode(renderGraphView.selectedNode, dragDelta);
	// }
	Vec2f view_scale = get_view_scale();
	ImGui::Text(
	    "mouseWheel: %f, delta: (%f, %f), dragDelta: "
	    "(%f, %f), view: (tl(%f, %f), br(%f, %f)), view_scale: (%f, %f)",
		io.MouseWheel,
	    delta.x,
	    delta.y,
	    dragDelta.x,
	    dragDelta.y,
	    renderGraphView.view.tl.x,
	    renderGraphView.view.tl.y,
	    renderGraphView.view.br.x,
	    renderGraphView.view.br.y,
		view_scale.x,
		view_scale.y);

	ImGui::End();
}


// void moveNode(int i, Vec2f dragDelta)
// {
// 	dragDelta = Vec2f(Vec2i(dragDelta / renderGraphView.outerNodeSize)) * outerNodeSize;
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
