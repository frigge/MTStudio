#include "hash.h"
#include "parser_base.h"

#include <numeric>
#include "stack.h"
#include "node_editor.h"

enum class NodeType
{
	RenderQueue,
	Module,
	RenderPass,
	Pipeline,
	DescriptorSet,
	Image,
	Buffer,
	Asset
};

struct RenderGraphView : GraphView
{
	hashmap<String, uint32_t> renderPassNodeMap;
	hashmap<String, uint32_t> pipelineNodeMap;
	hashmap<String, uint32_t> descriptorSetNodeMap;
	hashmap<String, uint32_t> imageNodeMap;
	hashmap<String, uint32_t> bufferNodeMap;
	Array<NodeType>           nodeTypes;
} renderGraphView;

Rect get_inner_node_rect(int i)
{
	return renderGraphView.nodes[i].rect;
}

Rect get_outer_node_rect(int i)
{
	return renderGraphView.nodes[i].rect;
}

Vec2f screen_to_graph_coords(Vec2f pos, const Rect &view)
{
	pos -= ImGui::GetWindowPos();
	pos /= ImGui::GetWindowSize();
	pos *= view.size();
	pos += view.tl;
	return pos;
}

Vec2f graph_to_screen_coords(Vec2f pos, const Rect &view)
{
	pos -= view.tl;
	pos /= view.size();
	pos *= ImGui::GetWindowSize();
	pos += ImGui::GetWindowPos();
	return pos;
}

Rect graph_to_screen_coords(const Rect &r, const Rect &view)
{
	return {graph_to_screen_coords(r.tl, view), graph_to_screen_coords(r.br, view)};
}

Vec2f get_graph_cursor_pos(const Rect &view)
{
	ImGuiIO &io     = ImGui::GetIO();
	return screen_to_graph_coords(io.MousePos, view);
}

bool inside_rect(Rect rect, Vec2f pos)
{
	if (pos.x > rect.tl.x && pos.x < rect.br.x && pos.y > rect.tl.y &&
		pos.y < rect.br.y)
		return true;
	return false;
}

bool inside_node(Vec2f pos, const Rect &nodeRect)
{
	return inside_rect(nodeRect, pos);
}

bool is_node_hovered(const Node &node, const Rect &view)
{
	return inside_node(get_graph_cursor_pos(view), node.rect) &&
	       !node.is_overlay_node;
}

void draw_node_include_chain(const RenderGraph::Graph &graph,
                             const String             &nodeIDStr)
{
	if (!graph.parser.nodeMap.contains(nodeIDStr)) { return; }

	for (uint32_t nodeIdx : graph.parser.nodeMap[nodeIDStr]) {
		const cfg::Node &node = graph.parser.nodes[nodeIdx];
		String module_msg     = include_chain_as_string(node.parser_state);
		String ret;
		ret.resize(256);
		ret.format("\n%s[%s:%i:%i]",
		           module_msg.begin(),
		           node.parser_state.filename.begin(),
		           node.parser_state.line,
		           node.parser_state.col);
		ImGui::Text("%s", ret.begin());
	}
}

void show_links(uint32_t nodeIdx)
{
	if (!renderGraphView.linkMap.contains(nodeIdx)) { return; }
	renderGraphView.any_node_hovered = true;
	for (auto &linkIdx : renderGraphView.linkMap[nodeIdx]) {
		auto &link       = renderGraphView.links[linkIdx];
		auto &startNode  = renderGraphView.nodes[link.start];
		auto &endNode    = renderGraphView.nodes[link.end];
		startNode.active = true;
		endNode.active   = true;
		renderGraphView.links[linkIdx].color.col_int = IM_COL32(255, 0, 0, 255);
	}
}

bool draw_node(RenderGraph::Graph &graph,
               GraphView &         graphView,
               int                 i,
               StringView          display_name)
{
	auto &node = graphView.nodes[i];
	if (node.color.col_int == 0) return false;

	bool hovered = is_node_hovered(node, renderGraphView.view);
	bool clicked = renderGraphView.selectedNode == i;

	auto *drawlist = ImGui::GetWindowDrawList();

	if (hovered) { show_links(i); }

	auto outerNodeRect = get_outer_node_rect(i);

	Rect drawRect = graph_to_screen_coords(outerNodeRect, renderGraphView.view);
	Color col = node.color;
	if (!node.is_overlay_node) {
		if (hovered || node.active) {
			col.r += 20;
			col.g += 20;
			col.b += 20;
		}
		if (!node.enabled || !node.active) {
			col.r *= 0.5;
			col.g *= 0.5;
			col.b *= 0.5;
		}
	}

	drawlist->AddRectFilled(drawRect.tl, drawRect.br, col.col_int, 2.f);

	bool is_renderqueue = renderGraphView.nodeTypes[i] == NodeType::RenderQueue;
	if (node.active || is_renderqueue) {
		if (!is_renderqueue) {
			Vec2f nodeSize = drawRect.size();

			Vec2f textSize = ImGui::CalcTextSize(display_name.begin());
			Rect  textRect = {drawRect.tl, drawRect.tl + textSize};
			if (textSize.x > nodeSize.x && !hovered)
				display_name = (StringBuilder() +
				                StringView(display_name.begin(), 5) + "...")
				                   .build();
		} else {
			display_name = node.name;
		}

		if (!hovered) {
			drawlist->AddText(drawRect.tl,
			                  IM_COL32(255, 255, 255, node.enabled ? 255 : 150),
			                  display_name.begin());
		}
	}
	
	if (!node.is_overlay_node) node.active = false;
	return hovered;
}

bool draw_rendergraph_node(RenderGraph::Graph &graph, Renderer &renderer, int i)
{
	auto &node = renderGraphView.nodes[i];
	StringView display_name = cfg::strip_module_names(node.name);
	if (draw_node(graph, renderGraphView, i, display_name)) {
		ImGui::BeginTooltip();
		ImGui::Text("%s", node.name.begin());
		StringBuilder nodeIDBuilder;
		switch (renderGraphView.nodeTypes[i]) {
		case NodeType::RenderPass: {
			nodeIDBuilder.add("RenderPass:");
			auto &rpNode = graph.getRenderPassNode(node.name.begin());
			ImGui::Text("Enabled: %s", rpNode.enabled ? "yes" : "no");
			if (ImGui::IsMouseClicked(0)) {
				rpNode.enable(graph, renderer, !rpNode.enabled);
			}
			ImGui::Text("Inherit resolution: %s",
			            rpNode.inherit_swapchain_resolution ? "true" : "false");
			ImGui::Text("Resolution: (%u, %u)", rpNode.width, rpNode.height);
			if (!rpNode.pre_transitions.empty()) {
				ImGui::Text("Pre Transitions:");
				for (auto &trans : rpNode.pre_transitions) {
					ImGui::Text(
					    "\t[%s] %s -> %s",
					    graph.imageNodes[trans.imageIdx].name.begin(),
					    vk::to_string(trans.transition.oldLayout).c_str(),
					    vk::to_string(trans.transition.newLayout).c_str());
				}
			}
			if (!rpNode.post_transitions.empty()) {
				ImGui::Text("Post Transitions:");
				for (auto &trans : rpNode.post_transitions) {
					ImGui::Text(
					    "\t[%s] %s -> %s",
					    graph.imageNodes[trans.imageIdx].name.begin(),
					    vk::to_string(trans.transition.oldLayout).c_str(),
					    vk::to_string(trans.transition.newLayout).c_str());
				}
			}
			break;
		}
		case NodeType::Pipeline: {
			nodeIDBuilder.add("Pipeline:");
			auto &pipelineNode = graph.getPipelineNode(node.name.begin());
			ImGui::Text("DescriptorSets:");
			for (const auto &dNodeIdx : pipelineNode.descriptorSets) {
				const auto &dNode = graph.descriptorSetNodes[dNodeIdx];
				ImGui::Text("\t%s", dNode.name.begin());
			}
			if (pipelineNode.type == RenderGraph::PipelineType::Compute)
				ImGui::Text("Compute Threads: %i",
				            pipelineNode.compute_threads);

			for (const auto &shaderInfo : pipelineNode.shaders) {
				const  auto &shaderNode = graph.shaderNodes[shaderInfo.idx];

				ImGui::Text("[%s:%s] %s",
				            shaderNode.name.begin(),
				            vk::to_string(shaderInfo.stage).c_str(),
				            shaderNode.byteCodeFileName.begin());
		    }
			break;
		}
		case NodeType::Asset: {
			nodeIDBuilder.add("Asset:");
			// auto &assetNode = graph.getAssetNode(node.name.begin());
			// ImGui::Text("ObjectCount: %i", assetNode.objectCount);
			break;
		}
		default: break;
		}
		nodeIDBuilder.add(node.name);
		String nodeIDStr = nodeIDBuilder.build();
		draw_node_include_chain(graph, nodeIDStr);
		ImGui::EndTooltip();
		return true;
	}
	return false;
}

void draw_rendergraph_nodes(RenderGraph::Graph &graph, Renderer &renderer)
{
	// for (uint32_t i = 0; i < graph.renderPassNodes.size(); ++i) {
	// 	auto &pass = renderer.passes[i];
	// 	bool enabled = pass.enabled;
	// 	auto &rpname = graph.renderPassNodes[i].name;
	// 	if (!renderGraphView.renderPassNodeMap.contains(rpname)) continue;

	// 	//TODO only the last instance of this node is enabled/disabled
	// 	uint32_t nIdx = renderGraphView.renderPassNodeMap[rpname];
	// 	renderGraphView.nodes[nIdx].enabled = enabled;
	// 	const auto &rpNode = graph.renderPassNodes[i];
	// 	for (uint32_t pIdx : rpNode.pipelines) {
	// 		const auto &pNode = graph.pipelineNodes[pIdx];
	// 		if (!renderGraphView.pipelineNodeMap.contains(pNode.name)) continue;
	// 		uint32_t nIdx = renderGraphView.pipelineNodeMap[pNode.name];
	// 		enabled = enabled && pNode.enabled;
	// 		renderGraphView.nodes[nIdx].enabled = enabled;
	// 	}
	// }

	for (uint32_t i = 0; i < renderGraphView.nodes.size(); ++i) {
		renderGraphView.any_node_hovered |= draw_rendergraph_node(graph, renderer, i);
	}
}

void draw_overview(const GraphView &graphView)
{
	auto *drawlist = ImGui::GetWindowDrawList();

	Rect viewRect     = renderGraphView.view;
	Rect boundingRect = renderGraphView.bounding_rect;

	Vec2f bounding_rect_size = boundingRect.size();
	Vec2f view_rect_size     = viewRect.size();
	Vec2f window_size        = ImGui::GetWindowSize();

	float bounds_aspect = bounding_rect_size.x / bounding_rect_size.y;
	float view_aspect   = view_rect_size.x / view_rect_size.y;
	float scale         = view_rect_size.x / bounding_rect_size.x;

	const float overview_rect_size = 100;
	const Vec2f margin             = {20, 20};

	Rect overview_bound_rect = {
	    {0, 0}, {overview_rect_size * bounds_aspect, overview_rect_size}};

	Rect overview_view_rect = {
	    {0, 0}, {overview_rect_size * view_aspect, overview_rect_size}};

	overview_view_rect *= scale;

	Vec2f offset = ImGui::GetWindowPos() +
	               (window_size - overview_bound_rect.size() - margin);

	overview_bound_rect += offset;
	overview_view_rect += offset;
	// overview_view_rect += overview_view_offset;

	drawlist->AddRectFilled(overview_bound_rect.tl,
	                        overview_bound_rect.br,
	                        IM_COL32(50, 50, 50, 255));
	drawlist->AddRectFilled(overview_view_rect.tl,
	                        overview_view_rect.br,
	                        IM_COL32(70, 70, 70, 150));
}

void add_link(uint32_t start, uint32_t end)
{
	if (!renderGraphView.linkMap.contains(end)) {
		renderGraphView.linkMap.insert(end, Array<uint32_t>());
	}
	if (!renderGraphView.linkMap.contains(start)) {
		renderGraphView.linkMap.insert(start, Array<uint32_t>());
	}

	renderGraphView.linkMap[start].add(renderGraphView.links.size());
	renderGraphView.linkMap[end].add(renderGraphView.links.size());
	renderGraphView.links.add({start, end});
}

void layout_descriptorset_nodes(const RenderGraph::Graph &graph)
{
	for (uint32_t descNodeIdx = 0;
	     descNodeIdx < graph.descriptorSetNodes.size();
	     ++descNodeIdx) {
		const auto &descNode = graph.descriptorSetNodes[descNodeIdx];
		renderGraphView.descriptorSetNodeMap.insert(
		    descNode.name, renderGraphView.nodes.size());
		renderGraphView.nodes.add({descNode.name, {}, 0, true, true, false});
		renderGraphView.nodeTypes.add(NodeType::DescriptorSet);

	}
	for (int i = 0; i < graph.pipelineNodes.size(); ++i) {
		const auto &pNode = graph.pipelineNodes[i];
		if (!renderGraphView.pipelineNodeMap.contains(pNode.name)) continue;
		for (uint32_t descIdx : pNode.descriptorSets) {
			const auto &descNode = graph.descriptorSetNodes[descIdx];
			add_link(renderGraphView.pipelineNodeMap[pNode.name],
			         renderGraphView.descriptorSetNodeMap[descNode.name]);
		}
	}
}

void layout_buffer_nodes(const RenderGraph::Graph &graph)
{
	for (uint32_t i = 0; i < graph.bufferNodes.size(); ++i) {
		auto &bufferNode = graph.bufferNodes[i];
		renderGraphView.bufferNodeMap.insert(bufferNode.name,
		                                     renderGraphView.nodes.size());
		renderGraphView.nodes.add(
		    {bufferNode.name, {}, 0, true, true, false});
		renderGraphView.nodeTypes.add(NodeType::Buffer);
	}

	for (uint32_t i = 0; i < graph.descriptorSetNodes.size(); ++i) {
		const auto &dNode = graph.descriptorSetNodes[i];
		if (!renderGraphView.descriptorSetNodeMap.contains(dNode.name))
			continue;

		for (const auto &desc : dNode.descriptors) {
			switch (desc.type) {
			case vk::DescriptorType::eStorageBuffer:
			case vk::DescriptorType::eUniformBuffer: {
				const auto &bufferNode = graph.bufferNodes[desc.idx];
				add_link(renderGraphView.descriptorSetNodeMap[dNode.name],
				         renderGraphView.bufferNodeMap[bufferNode.name]);
				break;
			}
			default: break;
			}
		}
	}
}

void layout_image_nodes(const RenderGraph::Graph & graph)
{
	for (uint32_t i = 0; i < graph.imageNodes.size(); ++i) {
		auto &imageNode = graph.imageNodes[i];
		renderGraphView.imageNodeMap.insert(imageNode.name,
		                                    renderGraphView.nodes.size());
		renderGraphView.nodes.add({imageNode.name, {}, 0, true, true, false});
		renderGraphView.nodeTypes.add(NodeType::Image);
	}

	for (uint32_t i = 0; i < graph.descriptorSetNodes.size(); ++i) {
		const auto &dNode = graph.descriptorSetNodes[i];
		if (!renderGraphView.descriptorSetNodeMap.contains(dNode.name))
			continue;

		for (const auto &desc : dNode.descriptors) {
			switch (desc.type) {
			case vk::DescriptorType::eStorageImage:
			case vk::DescriptorType::eCombinedImageSampler: {
				const uint32_t imgIdx = dNode.imageViewMeta[desc.idx].imageIdx;
				const auto &   imageNode = graph.imageNodes[imgIdx];
				add_link(renderGraphView.descriptorSetNodeMap[dNode.name],
				         renderGraphView.imageNodeMap[imageNode.name]);
				break;
			}
			default: break;
			}
		}
	}

	for (uint32_t i = 0; i < graph.renderPassNodes.size(); ++i) {
		const auto &rpNode = graph.renderPassNodes[i];
		if (!renderGraphView.renderPassNodeMap.contains(rpNode.name)) continue;

		for (const uint32_t imgIdx : rpNode.outputs) {
			const auto &imageNode = graph.imageNodes[imgIdx];
			add_link(renderGraphView.renderPassNodeMap[rpNode.name],
			         renderGraphView.imageNodeMap[imageNode.name]);
		}
	}
}

void layout_nodes(const RenderGraph::Graph &graph)
{
	renderGraphView.bounding_rect = {FLT_MAX, -FLT_MAX};

	float columnOffset = 100;
	for (uint32_t queueIdx = 0; queueIdx < graph.queues.size(); ++queueIdx) {
		Rect queueRect{FLT_MAX, -FLT_MAX};
		const auto &queue = graph.queues[queueIdx];

		uint32_t queueRectIdx = renderGraphView.nodes.size();
		String name = graph.renderPassNodes[queue.queue[queue.queue.size() - 1]].name;
		renderGraphView.nodes.add(
		    {name, queueRect, IM_COL32(80, 50, 20, 100), true, false, true});
		renderGraphView.nodeTypes.add(NodeType::RenderQueue);

		Stack<String>   moduleNames;
		Stack<uint32_t> moduleNodeIdx;
		for (uint32_t j = 0; j < queue.queue.size(); ++j) {
			Rect nodeRect =
			    Rect{Vec2f(0), Vec2f(1)} * renderGraphView.outerNodeSize;
			nodeRect += Vec2f(columnOffset, j > 0 ? queueRect.size().y : 0);
			queueRect |= nodeRect;

			const auto &rpNode = graph.renderPassNodes[queue.queue[j]];
			uint32_t module_depth = cfg::get_module_depth(rpNode.name);
			StringView nodeName(rpNode.name);
			for (int i = 0; i < moduleNames.size(); ++i) {
				auto moduleName = cfg::get_module_node_name(nodeName);
				//Module path is diverging from previous one, finish all module nodes
				if (StringView(moduleNames[i]) != moduleName) {
					while(moduleNames.size() > i) {
						moduleNames.pop();
						auto idx = moduleNodeIdx.pop();
						renderGraphView.nodes[idx].rect.tl -= Vec2f(20, 0);
						renderGraphView.nodes[idx].rect.br += 20;
						nodeRect += Vec2f(0, 20);
						queueRect |= renderGraphView.nodes[idx].rect;
						if (!moduleNodeIdx.empty()) {
							renderGraphView.nodes[moduleNodeIdx.top()].rect |=
							    renderGraphView.nodes[idx].rect;
						}
					}
				}
				else {
					nodeName = cfg::strip_first_module_name(nodeName);
				}
			}
			for (uint32_t i = moduleNames.size(); i < module_depth; ++i) {
				if (i == moduleNames.size() && j > 0) {
					nodeRect += Vec2f(0, 20);
				}
				String newModuleName(cfg::get_module_node_name(nodeName));
				nodeName = cfg::strip_first_module_name(nodeName);
				moduleNodeIdx.push(renderGraphView.nodes.size());
				moduleNames.push(newModuleName);
				Color moduleColor;
				moduleColor.a = 100;
				StringBuilder fullModuleNameBuilder;
				for (auto &name : moduleNames) {
					fullModuleNameBuilder.add(name);
				}	
				String fullModuleName = fullModuleNameBuilder.build();
				moduleColor.col_int = frg_hash::hash<String>::compute_hash(fullModuleName);
				renderGraphView.nodes.add({fullModuleName,
				                           {nodeRect.tl, -FLT_MAX},
				                           moduleColor.col_int,
				                           true,
				                           false,
				                           true});
				renderGraphView.nodeTypes.add(NodeType::Module);
				nodeRect += Vec2f(0, 20);
			}
			if (!moduleNodeIdx.empty())
				renderGraphView.nodes[moduleNodeIdx.top()].rect |= nodeRect;

			uint32_t rpNodeIdx = renderGraphView.nodes.size();
			renderGraphView.renderPassNodeMap.insert(rpNode.name, rpNodeIdx);
			renderGraphView.nodes.add({rpNode.name,
			                           nodeRect,
			                           IM_COL32(200, 150, 150, 255),
			                           true,
			                           true,
			                           false});
			renderGraphView.nodeTypes.add(NodeType::RenderPass);

			for (uint32_t k = 0; k < rpNode.pipelines.size(); ++k) {
				const auto &pipeNode = graph.pipelineNodes[rpNode.pipelines[k]];
				if (renderGraphView.pipelineNodeMap.contains(pipeNode.name)) continue;
				Vec2f offset(
				    !k ? renderGraphView.outerNodeSize.x + 80 : 0,
				    !k ? 0 : -1.f * (renderGraphView.outerNodeSize.y + 20));
				nodeRect -= offset;
				renderGraphView.bounding_rect |= nodeRect;
				queueRect |= nodeRect;

				uint32_t pipeNodeIdx = renderGraphView.nodes.size();
				add_link(pipeNodeIdx, rpNodeIdx);
				renderGraphView.pipelineNodeMap.insert(pipeNode.name,
				                                       pipeNodeIdx);
				renderGraphView.nodes.add({pipeNode.name,
				                           nodeRect,
				                           IM_COL32(150, 200, 150, 255),
				                           true,
				                           true,
				                           false});
				renderGraphView.nodeTypes.add(NodeType::Pipeline);
			}
		}
		while (!moduleNames.empty()) {
			moduleNames.pop();
			auto idx = moduleNodeIdx.pop();
			renderGraphView.nodes[idx].rect.tl -= Vec2f(20, 0);
			renderGraphView.nodes[idx].rect.br += 20;
			if (!moduleNodeIdx.empty()) {
				renderGraphView.nodes[moduleNodeIdx.top()].rect |=
				    renderGraphView.nodes[idx].rect;
			}
		}
		queueRect.tl -= 20;
		queueRect.br += 20;
		renderGraphView.nodes[queueRectIdx].rect = queueRect;
		columnOffset += 100 + queueRect.size().x;
		renderGraphView.bounding_rect |= queueRect;
	}

	layout_descriptorset_nodes(graph);
	layout_image_nodes(graph);
	layout_buffer_nodes(graph);
}

void reset_view()
{
	renderGraphView.view = {ImGui::GetWindowPos(),
	                        ImGui::GetWindowPos() + ImGui::GetWindowSize()};
	auto view_rect       = renderGraphView.view.size();
	Vec2f scale = renderGraphView.bounding_rect.size() / view_rect;

	float final_scale = scale.x;
	if (scale.y > scale.x) { final_scale = scale.y; }

	renderGraphView.view *= final_scale;

	Vec2f offset =
	    renderGraphView.view.center() - renderGraphView.bounding_rect.center();
	renderGraphView.view -= offset;
}

void begin_node_graph(GraphView &graphView)
{
	float buttonHeight = ImGui::GetItemRectSize().x;
	ImGui::Dummy(ImGui::GetWindowSize() - Vec2f(0, buttonHeight));

	if (!graphView.initialized) {
		graphView.initialized      = true;
		graphView.any_node_hovered = false;
		reset_view();
	}

	//correcting aspect ratio in case window size has changed
	// Vec2f window_size   = ImGui::GetWindowSize();
	// float window_aspect = window_size.x / window_size.y;
	// float view_aspect   = graphView.view.aspect();

	// Vec2f tl = graphView.view.tl;
	// graphView.view.tl -= tl;
	// graphView.view.br.x = graphView.view.br.y * window_aspect;
	// // graphView.view *= window_aspect / view_aspect;
	// graphView.view.tl += tl;

	static bool  was_pressed  = false;
	static bool  dragging     = false;
	bool         was_dragging = dragging;
	bool         mouseDown = ImGui::IsMouseDown(0) && ImGui::IsWindowHovered();
	bool         pressed   = !was_pressed && mouseDown;
	bool         released  = was_pressed && !mouseDown;
	static Vec2f mousePressStart;

	Vec2f dragDelta{0};
	if (pressed) {
		was_pressed     = true;
		mousePressStart = ImGui::GetMousePos();
	}

	Vec2f delta = ImGui::GetMousePos() - mousePressStart;
	if (released) {
		was_pressed  = false;
		was_dragging = false;
		dragging     = false;
		delta        = Vec2f{0, 0};
	}

	if (mouseDown && !dragging) {
		dragging = !pressed && mouseDown && dot(delta, delta) > 4;
	}
	if (dragging) {
		dragDelta       = delta;
		mousePressStart = ImGui::GetMousePos();
	}

	ImGuiIO &io = ImGui::GetIO();
	if (io.MouseWheel != 0 && ImGui::IsWindowHovered()) {
		Vec2f mpos = get_graph_cursor_pos(graphView.view);
		Rect  view = graphView.view;
		view -= mpos;

		// scale view
		static constexpr float scale_speed = 1.1f;
		float                  new_scale   = 1.f;
		if (io.MouseWheel > 0) {
			new_scale *= io.MouseWheel * scale_speed;
		} else {
			new_scale /= abs(io.MouseWheel) * scale_speed;
		}
		view *= new_scale;
		view += mpos;
		graphView.view = view;
	}
	dragDelta *= (graphView.view.size()) / ImGui::GetWindowSize();
	graphView.view -= dragDelta;

	for (auto &link : graphView.links) {
		auto &startNode = graphView.nodes[link.start];
		auto &endNode   = graphView.nodes[link.end];
		if (link.color.col_int > 0 && startNode.color.col_int > 0 &&
		    endNode.color.col_int > 0) {
			auto *drawList = ImGui::GetWindowDrawList();
			drawList->AddLine(
			    graph_to_screen_coords(startNode.rect.center(), graphView.view),
			    graph_to_screen_coords(endNode.rect.center(), graphView.view),
			    link.color.col_int,
			    2.f);
		} else if (!renderGraphView.any_node_hovered) {
			startNode.active = true;
			endNode.active   = true;
		}
		link.color.col_int = 0;
	}

	// we need the information from last time for the links
	graphView.any_node_hovered = false;
}

void draw_node_graph(App &app, RenderGraph::Graph &graph, Renderer &renderer)
{
	if (!app.windows.set.contains("RenderGraph")) return;
	if (!ImGui::Begin(
	        "RenderGraph", nullptr, ImGuiWindowFlags_NoFocusOnAppearing)) {
		ImGui::End();
		return;
	}

	if (ImGui::BeginChild("RenderGraph ResourceList", ImVec2(250, 0))) {
	// if (ImGui::BeginChild("RenderGraph ResourceList")) {
		ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow |
		                           ImGuiTreeNodeFlags_OpenOnDoubleClick;

		static String filter;
		ImGui::InputText("Filter", filter.begin(), filter.capacity());
		filter.updateSize();
		static Array<uint32_t> *selectedLinks = nullptr;
		auto is_linked_to_selection = [&selectedLinks] (uint32_t viewNodeIdx) {
			if (selectedLinks) {
				for (uint32_t linkIdx : *selectedLinks) {
					const auto &link = renderGraphView.links[linkIdx];
					if (link.start == viewNodeIdx || link.end == viewNodeIdx) {
						return true;
					}
				}
			}
			return false;
		};
		static uint32_t selectedNodeIdx = ~0u;
		static uint32_t hoveredNodeIdx = ~0u;
		if (ImGui::TreeNodeEx("DescriptorSets", flags)) {
			for (const auto &node : graph.descriptorSetNodes) {
				uint32_t viewNodeIdx = renderGraphView.descriptorSetNodeMap[node.name];

				if (selectedLinks) {
					if (!is_linked_to_selection(viewNodeIdx)) continue;
				} else if (!(filter.empty() || node.name.contains(filter))) {
					continue;
				}
				auto nodeFlags = flags;
				if (selectedNodeIdx == viewNodeIdx) nodeFlags |= ImGuiTreeNodeFlags_Selected;
				if (ImGui::TreeNodeEx(node.name.begin(), nodeFlags)) {
					auto &descNode =
					    graph.getDescriptorSetNode(node.name.begin());
					for (const auto &desc : descNode.descriptors) {
						const char *descTypeStr;

						String descName;
						switch (desc.type) {
						case vk::DescriptorType::eStorageImage:
							descTypeStr = "Storage Image";
							descName =
							    graph
							        .imageNodes[descNode.imageViewMeta[desc.idx]
							                        .imageIdx]
							        .name;
							break;
						case vk::DescriptorType::eCombinedImageSampler:
							descTypeStr = "Texture";
							descName =
							    graph
							        .imageNodes[descNode.imageViewMeta[desc.idx]
							                        .imageIdx]
							        .name;
							break;
						case vk::DescriptorType::eStorageBuffer:
							descTypeStr = "Storage Buffer";
							descName    = graph.bufferNodes[desc.idx].name;
							break;
						case vk::DescriptorType::eUniformBuffer:
							descTypeStr = "Uniform Buffer";
							descName    = graph.bufferNodes[desc.idx].name;
							break;
						default: break;
						}
						ImGui::Text("%i: %s (%s)",
						            desc.binding,
						            descName.begin(),
						            descTypeStr);
					}
					draw_node_include_chain(
					    graph, ("DescriptorSet:" + node.name).build());
					ImGui::TreePop();
				}
				if (ImGui::IsItemHovered()) {
					hoveredNodeIdx = viewNodeIdx;
				}
						
				if (ImGui::IsItemClicked()) {
					if (selectedNodeIdx == viewNodeIdx) {
						selectedNodeIdx = ~0u;
					} else {
						selectedNodeIdx = viewNodeIdx;
					}
				}
			}
			ImGui::TreePop();
		}
		if (ImGui::TreeNodeEx("Buffers", flags)) {
			for (const auto &node : graph.bufferNodes) {
				uint32_t viewNodeIdx = renderGraphView.bufferNodeMap[node.name];
				if (!(filter.empty()
				      || node.name.contains(filter)
				      || is_linked_to_selection(viewNodeIdx))) continue;
				auto nodeFlags = flags;
				if (selectedNodeIdx == viewNodeIdx) nodeFlags |= ImGuiTreeNodeFlags_Selected;
				if (ImGui::TreeNodeEx(node.name.begin(), nodeFlags)) {
					auto &bufferNode = graph.getBufferNode(node.name.begin());
					ImGui::Text("Size %zu", bufferNode.size);
					ImGui::Text("Double Buffered: %s",
					            bufferNode.per_swapchain_image ? "ON" : "OFF");
					draw_node_include_chain(graph,
											("BufferNode:" + node.name).build());
					ImGui::TreePop();
				}
				if (ImGui::IsItemClicked()) {
					if (selectedNodeIdx == viewNodeIdx) {
						selectedNodeIdx = ~0u;
					} else {
						selectedNodeIdx = viewNodeIdx;
						if (renderGraphView.linkMap.contains(viewNodeIdx)) {
							selectedLinks = &renderGraphView.linkMap[viewNodeIdx];
						}
					}
				}
			}
			ImGui::TreePop();
		}
		if (ImGui::TreeNodeEx("Images", flags)) {
			for (const auto &node : graph.imageNodes) {
				uint32_t viewNodeIdx = renderGraphView.imageNodeMap[node.name];
				if (!(filter.empty()
				      || node.name.contains(filter)
				      || is_linked_to_selection(viewNodeIdx))) continue;
				auto nodeFlags = flags;
				if (selectedNodeIdx == viewNodeIdx) nodeFlags |= ImGuiTreeNodeFlags_Selected;
				if (ImGui::TreeNodeEx(node.name.begin(), nodeFlags)) {
					uint32_t imgNodeIdx = graph.imageNodeMap[node.name];
					auto    &imageNode  = graph.imageNodes[imgNodeIdx];
					const char *inherit_mode{nullptr};
					switch (imageNode.inherit_swapchain_resolution) {
					case RenderGraph::ImageNode::SWAPCHAIN:
						inherit_mode = "Swapchain";
						break;
					case RenderGraph::ImageNode::RENDERPASS:
						inherit_mode = "RenderPass";
						break;
					default: break;
					}
					ImGui::Text("Width: %i Height: %i",
					            imageNode.width,
					            imageNode.height);
					ImGui::Text("Array Size: %i", imageNode.array_size);
					ImGui::Text("Format: %s",
					            vk::to_string(imageNode.format).c_str());
					ImGui::Text("Double Buffered: %s",
					            imageNode.per_swapchain_image ? "ON" : "OFF");
					if (inherit_mode) {
						ImGui::Text("Inherit Resolution: %s", inherit_mode);
					}

					ImGui::Text("Usages:");
					for (auto &usage : graph.imageUsages[imgNodeIdx]) {
						String rp   = "output";
						String pipe = "output";
						if (usage.renderPassNodeIdx != ~0u) {
							rp = graph.renderPassNodes[usage.renderPassNodeIdx]
							         .name;
						}
						if (usage.pipelineNodeIdx != ~0u) {
							pipe =
							    graph.pipelineNodes[usage.pipelineNodeIdx].name;
						}
						ImGui::Text("  %s (%s) - %s",
						            rp.begin(),
						            pipe.begin(),
						            vk::to_string(usage.neededLayout).c_str());
					}

					for (int i = 0; i < graph.descriptorSetNodes.size(); ++i) {
						const auto &descNode = graph.descriptorSetNodes[i];
						if (descNode.descriptors.size() == 1 &&
						    descNode.descriptors[0].type ==
						        vk::DescriptorType::eCombinedImageSampler &&
						    descNode.imageViewMeta[0].imageIdx == imgNodeIdx) {
							uint32_t width  = imageNode.width;
							uint32_t height = imageNode.height;
							if (width > 256 || height > 256) {
								if (width > height) {
									height = height * (256.f / width);
									width  = 256;
								} else {
									width  = width * (256.f / height);
									height = 256;
								}
							}
							ImGui::Image((ImTextureID)intptr_t(i),
							             ImVec2(width, height));
						}
					}
					draw_node_include_chain(graph,
					                        ("ImageNode:" + node.name).build());
					ImGui::TreePop();
				}

				if (ImGui::IsItemClicked()) {
					if (selectedNodeIdx == viewNodeIdx) {
						selectedNodeIdx = ~0u;
					} else {
						selectedNodeIdx = viewNodeIdx;
						if (renderGraphView.linkMap.contains(viewNodeIdx)) {
							selectedLinks = &renderGraphView.linkMap[viewNodeIdx];
						}
					}
				}
			}
			ImGui::TreePop();
		}
		if (ImGui::Button("Recenter View")) { renderGraphView.initialized = false; }

		if (selectedNodeIdx < ~0u) {
			show_links(selectedNodeIdx);
		} else if (hoveredNodeIdx < ~0u) {
			show_links(hoveredNodeIdx);
		} else {
			selectedLinks = nullptr;
		}
	}
	ImGui::EndChild();
	ImGui::SameLine();
	if (renderGraphView.nodes.empty()) {
		layout_nodes(graph);
	}
	if (ImGui::BeginChild("Node Editor")) {
		begin_node_graph(renderGraphView);
		draw_rendergraph_nodes(graph, renderer);
		// draw_overview(renderGraphView);
	}
	ImGui::EndChild();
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
