#include "hash.h"
#include "parser_base.h"

#include <numeric>
#include "node_editor.h"

enum class NodeType
{
	Overlay,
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

bool draw_node(RenderGraph::Graph &graph,
               GraphView &         graphView,
               int                 i,
               StringView          display_name)
{
	auto &node = graphView.nodes[i];

	bool hovered = is_node_hovered(node, renderGraphView.view);
	bool clicked = renderGraphView.selectedNode == i;

	auto *drawlist = ImGui::GetWindowDrawList();

	uint32_t color = node.color;
	if (clicked) {
		color = color << 1;
	}
	if (hovered) {
		color += 1;
	}
	if (renderGraphView.linkMap.contains(i)) {
		if (hovered) {
			for (auto &linkIdx : renderGraphView.linkMap[i]) {
				renderGraphView.links[linkIdx].color.col_int =
				    IM_COL32(255, 0, 0, 255);
			}
		}
	}

	auto outerNodeRect = get_outer_node_rect(i);

	Rect drawRect = graph_to_screen_coords(outerNodeRect, renderGraphView.view);
	Color col;
	col.col_int = color;
	if (!node.enabled) {
		col.r *= 0.5;
		col.g *= 0.5;
		col.b *= 0.5;
		col.a = 100;
	}
	drawlist->AddRectFilled(drawRect.tl, drawRect.br, col.col_int);

	Vec2f nodeSize = drawRect.size();

	Vec2f textSize = ImGui::CalcTextSize(display_name.begin());
	Rect  textRect = {drawRect.tl, drawRect.tl + textSize};
	if (textSize.x > nodeSize.x && !hovered)
		display_name =
		    (StringBuilder() + StringView(display_name.begin(), 5) + "...").build();

	if (!hovered) {
		drawlist->AddText(drawRect.tl,
		                  IM_COL32(255, 255, 255, node.enabled ? 255 : 150),
		                  display_name.begin());
	} 
	return hovered;
}

bool draw_rendergraph_node(RenderGraph::Graph &graph, int i)
{
	auto &node = renderGraphView.nodes[i];
	StringView display_name = cfg::strip_module_names(node.name);
	if (draw_node(graph, renderGraphView, i, display_name)) {
		ImGui::BeginTooltip();
		ImGui::Text("%s", node.name.begin());
		switch (renderGraphView.nodeTypes[i]) {
		case NodeType::RenderPass: {
			auto &rpNode = graph.getRenderPassNode(node.name.begin());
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
			auto &pipelineNode = graph.getPipelineNode(node.name.begin());
			if (pipelineNode.type == RenderGraph::PipelineType::Compute)
				ImGui::Text("Compute Threads: %i",
				            pipelineNode.compute_threads);
			break;
		}
		case NodeType::Buffer: {
			auto &bufferNode = graph.getBufferNode(node.name.begin());
			ImGui::Text("Size %zu", bufferNode.size);
			break;
		}
		case NodeType::Image: {
			uint32_t    imgNodeIdx = graph.imageNodeMap[node.name];
			auto &      imageNode  = graph.imageNodes[imgNodeIdx];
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
			ImGui::Text(
			    "Width: %i Height: %i", imageNode.width, imageNode.height);
			ImGui::Text("Format: %s", vk::to_string(imageNode.format).c_str());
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
					rp = graph.renderPassNodes[usage.renderPassNodeIdx].name;
				}
				if (usage.pipelineNodeIdx != ~0u) {
					pipe = graph.pipelineNodes[usage.pipelineNodeIdx].name;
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
							width = 256;
						} else {
							width = width * (256.f / height);
							height = 256;
						}
					}
					ImGui::Image((ImTextureID)intptr_t(i), ImVec2(width, height));
				}
			}
			break;
		}
		case NodeType::DescriptorSet: {
			auto &descNode = graph.getDescriptorSetNode(node.name.begin());
			for (const auto &desc : descNode.descriptors) {
				const char *descTypeStr;

				String descName;
				switch (desc.type) {
				case vk::DescriptorType::eStorageImage:
					descTypeStr = "Storage Image";
					descName    = graph
					               .imageNodes[descNode.imageViewMeta[desc.idx]
					                               .imageIdx]
					               .name;
					break;
				case vk::DescriptorType::eCombinedImageSampler:
					descTypeStr = "Texture";
					descName    = graph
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
				ImGui::Text(
				    "%i: %s (%s)", desc.binding, descName.begin(), descTypeStr);
			}
			break;
		}
		case NodeType::Asset: {
			auto &assetNode = graph.getAssetNode(node.name.begin());
			ImGui::Text("ObjectCount: %i", assetNode.objectCount);
			break;
		}
		default: break;
		}
		ImGui::EndTooltip();
		return true;
	}
	return false;
}
	 

void draw_rendergraph_nodes(RenderGraph::Graph &graph, Renderer &renderer)
{
	for (uint32_t i = 0; i < graph.renderPassNodes.size(); ++i) {
		auto &pass = renderer.passes[i];
		bool enabled = pass.enabled;
		auto &rpname = graph.renderPassNodes[i].name;
		if (!renderGraphView.renderPassNodeMap.contains(rpname)) continue;
		uint32_t nIdx = renderGraphView.renderPassNodeMap[rpname];
		renderGraphView.nodes[nIdx].enabled = enabled;
		const auto &rpNode = graph.renderPassNodes[i];
		for (uint32_t pIdx : rpNode.pipelines) {
			const auto &pNode = graph.pipelineNodes[pIdx];
			if (!renderGraphView.pipelineNodeMap.contains(pNode.name)) continue;
			uint32_t nIdx = renderGraphView.pipelineNodeMap[pNode.name];
			enabled = enabled && pNode.enabled;
			renderGraphView.nodes[nIdx].enabled = enabled;
			for (uint32_t dIdx : pNode.descriptorSets) {
				const auto &dNode = graph.descriptorSetNodes[dIdx];
				if (!renderGraphView.descriptorSetNodeMap.contains(dNode.name)) continue;
				uint32_t nIdx = renderGraphView.descriptorSetNodeMap[dNode.name];
				renderGraphView.nodes[nIdx].enabled = enabled;
			}
		}
	}

	for (uint32_t i = 0; i < renderGraphView.nodes.size(); ++i) {
		renderGraphView.any_node_hovered |= draw_rendergraph_node(graph, i);
	}
}

void draw_overview(const GraphView &graphView)
{
	auto *drawlist = ImGui::GetWindowDrawList();
	Rect  viewRect = renderGraphView.view;
	Rect  boundingRect = renderGraphView.bounding_rect;
	Vec2f view_size = viewRect.size();
	Vec2f window_size = ImGui::GetWindowSize();

	float aspect = window_size.x / window_size.y;
	viewRect -= ImGui::GetWindowPos();
	float scale = view_size.x;
	if (view_size.x < view_size.y) {
		scale = view_size.y;
	}
	viewRect *= scale;
	viewRect *= 90;
	viewRect += window_size - Vec2f{100 * aspect, 100} - Vec2f{10, 10};
	boundingRect -= ImGui::GetWindowPos();
	boundingRect *= scale;
	boundingRect *= 90;
	boundingRect += window_size - Vec2f{100 * aspect, 100} - Vec2f{10, 10};

	drawlist->AddRectFilled(boundingRect.tl, boundingRect.br, IM_COL32(50, 50, 50, 255));
	drawlist->AddRectFilled(viewRect.tl, viewRect.br, IM_COL32(100, 100, 100, 150));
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

Array<Vec2f> init_nodes(hashmap<String, uint32_t> &nodeMap,
                        const Array<String> &      names,
                        NodeType                   type,
                        ImU32                      color)
{
	float offset = renderGraphView.bounding_rect.tl.x -
	               renderGraphView.outerNodeSize.x - 20;

	for (int i = 0; i < names.size(); ++i) {
		const auto &name = names[i];
		if (name == "") continue;
		Rect nodeRect =
		    Rect{Vec2f(0), Vec2f(1)} * renderGraphView.outerNodeSize;

		nodeRect += Vec2f(offset, (renderGraphView.outerNodeSize.y + 20) * i);
		renderGraphView.bufferNodeMap.insert(bufferNode.name,
		                                     renderGraphView.nodes.size());
		renderGraphView.nodes.add({bufferNode.name,
		                           nodeRect,
		                           IM_COL32(200, 150, 200, 255),
		                           true,
		                           false});
		renderGraphView.nodeTypes.add(NodeType::Buffer);

		renderGraphView.bounding_rect |= nodeRect;
	}

	Array<Vec2f> yPositions;
	yPositions.resize(names.size());
	for (auto &v : yPositions) {
		v = Vec2f(0, 0);
	}
	return yPositions;
}

void compute_node_layout(const hashmap<String, uint32_t> &nodeMap,
                         const Array<String> &            names,
                         const Array<Vec2f> &             yPositions)
{
	struct OrderHelper
	{
		uint32_t idx;
		float    height;
	};

	Array<OrderHelper> order;
	for (uint32_t i = 0; i < names.size(); ++i) {
		if (names[i] == "") continue;
		OrderHelper oh;
		oh.idx    = i;
		auto &node      = renderGraphView.nodes[nodeMap[names[i]]];
		oh.height = yPositions[i].y / yPositions[i].x;
		order.add(oh);
	}

	std::sort(order.begin(), order.end(), [](const auto &a, const auto &b) {
		return a.height < b.height;
	});

	for (uint32_t i = 0; i < order.size(); ++i) {
		auto &node = renderGraphView.nodes[nodeMap[names[order[i].idx]]];
		float nodeYPos = renderGraphView.bounding_rect.tl.y +
		                 (renderGraphView.bounding_rect.size().y) *
		                     ((i + 0.5f) / order.size());
		node.rect += Vec2f(0, nodeYPos - node.rect.tl.y);
	}
}

void layout_buffer_nodes(const RenderGraph::Graph &graph)
{
	Array<String> names;
	for (const auto &bufferNode : graph.bufferNodes) {
		if (!bufferNode.size || !bufferNode.usage)
			names.add("");
		else
			names.add(bufferNode.name);
	}

	Array<Vec2f> yPositions = init_nodes(renderGraphView.bufferNodeMap,
	                                     names,
										 NodeType::Buffer,
	                                     IM_COL32(200, 150, 200, 255));

	for (uint32_t i = 0; i < graph.descriptorSetNodes.size(); ++i) {
		const auto &dNode = graph.descriptorSetNodes[i];
		if (!renderGraphView.descriptorSetNodeMap.contains(dNode.name))
			continue;

		for (const auto &desc : dNode.descriptors) {
			switch (desc.type) {
			case vk::DescriptorType::eStorageBuffer:
			case vk::DescriptorType::eUniformBuffer: {
				const auto &bufferNode = graph.bufferNodes[desc.idx];
				const Vec2f descPos =
				    renderGraphView
				        .nodes[renderGraphView.descriptorSetNodeMap[dNode.name]]
				        .rect.tl;
				yPositions[desc.idx] += Vec2f(1, descPos.y);
				add_link(renderGraphView.descriptorSetNodeMap[dNode.name],
				         renderGraphView.bufferNodeMap[bufferNode.name]);
				break;
			}
			default: break;
			}
		}
	}

	compute_node_layout(renderGraphView.bufferNodeMap, names, yPositions);
}

void layout_image_nodes(const RenderGraph::Graph & graph)
{
	float offset = renderGraphView.bounding_rect.tl.x -
	               renderGraphView.outerNodeSize.x - 20;
	for (uint32_t i = 0; i < graph.imageNodes.size(); ++i) {
		auto &imageNode = graph.imageNodes[i];
		Rect  nodeRect =
		    Rect{Vec2f(0), Vec2f(1)} * renderGraphView.outerNodeSize;

		nodeRect += Vec2f(offset, (renderGraphView.outerNodeSize.y + 20) * i);
		nodeMap.insert(imageNode.name, renderGraphView.nodes.size());
		renderGraphView.nodes.add({imageNode.name,
		                           nodeRect,
		                           IM_COL32(150, 200, 200, 255),
		                           true,
		                           false});
		renderGraphView.nodeTypes.add(NodeType::Image);

		renderGraphView.bounding_rect |= nodeRect;
	}
	Array<Vec2f> yPositions = init_nodes(renderGraphView.imageNodeMap,
	                                     names,
	                                     NodeType::Image,
	                                     IM_COL32(150, 200, 200, 255));

	for (uint32_t i = 0; i < graph.descriptorSetNodes.size(); ++i) {
		const auto &dNode = graph.descriptorSetNodes[i];
		if (!renderGraphView.descriptorSetNodeMap.contains(dNode.name))
			continue;

		for (const auto &desc : dNode.descriptors) {
			switch (desc.type) {
			case vk::DescriptorType::eStorageImage:
			case vk::DescriptorType::eCombinedImageSampler: {
				const uint32_t imgIdx = dNode.imageViewMeta[desc.idx].imageIdx;
				const auto &   imgNode = graph.imageNodes[imgIdx];
				const Vec2f    descPos =
				    renderGraphView
				        .nodes[renderGraphView.descriptorSetNodeMap[dNode.name]]
				        .rect.tl;
				yPositions[imgIdx] += Vec2f(1, descPos.y);
				add_link(renderGraphView.descriptorSetNodeMap[dNode.name],
				         renderGraphView.imageNodeMap[imgNode.name]);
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
			const Vec2f rpPos =
			    renderGraphView
			        .nodes[renderGraphView.renderPassNodeMap[rpNode.name]]
			        .rect.tl;
			yPositions[imgIdx] += Vec2f(1, rpPos.y);
			add_link(renderGraphView.renderPassNodeMap[rpNode.name],
			         renderGraphView.imageNodeMap[imageNode.name]);
		}
	}

	compute_node_layout(renderGraphView.imageNodeMap, names, yPositions);
}

void layout_descriptorset_nodes(const RenderGraph::Graph & graph)
{
	Array<String> names;
	for (const auto &descNode : graph.descriptorSetNodes) {
		if (descNode.name.contains("output_") ||
		    descNode.name.contains("_output"))
			names.add("");
		else
			names.add(descNode.name);
	}
	Array<Vec2f> yPositions = init_nodes(renderGraphView.descriptorSetNodeMap,
	                                     names,
	                                     NodeType::DescriptorSet,
	                                     IM_COL32(150, 150, 200, 255));

	for (uint32_t i = 0; i < graph.pipelineNodes.size(); ++i) {
		const auto &pNode = graph.pipelineNodes[i];
		if (!renderGraphView.pipelineNodeMap.contains(pNode.name)) continue;

		for (uint32_t dIdx : pNode.descriptorSets) {
			auto &dNode = graph.descriptorSetNodes[dIdx];
			if (!renderGraphView.descriptorSetNodeMap.contains(dNode.name))
				continue;

			auto pPos = renderGraphView
			                .nodes[renderGraphView.pipelineNodeMap[pNode.name]]
			                .rect.tl;
			yPositions[dIdx] += Vec2f(1, pPos.y);
			add_link(renderGraphView.pipelineNodeMap[pNode.name],
			         renderGraphView.descriptorSetNodeMap[dNode.name]);
		}
	}

	compute_node_layout(
	    renderGraphView.descriptorSetNodeMap, names, yPositions);
}

void layout_nodes(const RenderGraph::Graph &graph)
{
	renderGraphView.bounding_rect = {FLT_MAX, -FLT_MAX};

	float columnOffset = 100;
	for (uint32_t queueIdx = 0; queueIdx < graph.queues.size(); ++queueIdx) {
		Rect queueRect{FLT_MAX, -FLT_MAX};
		const auto &queue = graph.queues[queueIdx];

		uint32_t queueRectIdx = renderGraphView.nodes.size();
		String name = String().format("Queue %i", queueIdx);
		renderGraphView.nodes.add({name,
		                           queueRect,
		                           IM_COL32(80, 50, 20, 100),
		                           true,
		                           true});
		renderGraphView.nodeTypes.add(NodeType::Overlay);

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
				if (StringView(moduleNames[i]) != moduleName) {
					while(moduleNames.size() > i) {
						moduleNames.pop();
						auto idx = moduleNodeIdx.pop();
						renderGraphView.nodes[idx].rect.tl -= Vec2f(20, 0);
						renderGraphView.nodes[idx].rect.br += 20;
						nodeRect += Vec2f(0, 20);
						queueRect |= renderGraphView.nodes[idx].rect;
						if (!moduleNodeIdx.empty()) {
							renderGraphView.nodes[moduleNodeIdx.last()].rect |=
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
				moduleColor.col_int = frg_hash::xorshift32(moduleNodeIdx.last());
				moduleColor.a = 100;
				renderGraphView.nodes.add({newModuleName,
				                           {nodeRect.tl, -FLT_MAX},
				                           moduleColor.col_int,
				                           true,
				                           true});
				renderGraphView.nodeTypes.add(NodeType::Overlay);
				nodeRect += Vec2f(0, 20);
			}
			if (!moduleNodeIdx.empty())
				renderGraphView.nodes[moduleNodeIdx.last()].rect |= nodeRect;

			renderGraphView.renderPassNodeMap.insert(
			    rpNode.name, renderGraphView.nodes.size());
			renderGraphView.nodes.add({rpNode.name,
			                           nodeRect,
			                           IM_COL32(200, 150, 150, 255),
			                           true,
			                           false});
			renderGraphView.nodeTypes.add(NodeType::RenderPass);

			for (uint32_t k = 0; k < rpNode.pipelines.size(); ++k) {
				const auto &pipeNode = graph.pipelineNodes[rpNode.pipelines[k]];
				if (renderGraphView.pipelineNodeMap.contains(pipeNode.name)) continue;
				Vec2f offset(!k ? renderGraphView.outerNodeSize.x + 50 : 0,
				             (renderGraphView.outerNodeSize.y + 20) * k);
				nodeRect -= offset;
				renderGraphView.bounding_rect |= nodeRect;
				queueRect |= nodeRect;

				uint32_t pipeNodeIdx = renderGraphView.nodes.size();
				add_link(pipeNodeIdx, renderGraphView.renderPassNodeMap[rpNode.name]);
				renderGraphView.pipelineNodeMap.insert(pipeNode.name,
				                                       pipeNodeIdx);
				renderGraphView.nodes.add({pipeNode.name,
				                           nodeRect,
				                           IM_COL32(150, 200, 150, 255),
				                           true,
				                           false});
				renderGraphView.nodeTypes.add(NodeType::Pipeline);
				for (uint32_t dIdx = 0; dIdx < pipeNode.descriptorSets.size();
				     ++dIdx) {
					const auto &descriptorSetNode =
					    graph.descriptorSetNodes[pipeNode.descriptorSets[dIdx]];
					if (renderGraphView.descriptorSetNodeMap.contains(
					        descriptorSetNode.name))
						continue;
					Vec2f offset(!dIdx ? -1.f * (renderGraphView.outerNodeSize.x + 50) : 0,
								(renderGraphView.outerNodeSize.y + 20) * dIdx);
					nodeRect += offset;
					renderGraphView.bounding_rect |= nodeRect;
					queueRect |= nodeRect;

					uint32_t descNodeIdx = renderGraphView.nodes.size();
					add_link(renderGraphView.pipelineNodeMap[pipeNode.name], descNodeIdx);
					renderGraphView.descriptorSetNodeMap.insert(
					    descriptorSetNode.name, descNodeIdx);
					renderGraphView.nodes.add({descriptorSetNode.name,
					                           nodeRect,
					                           IM_COL32(150, 150, 200, 255),
					                           true,
					                           false});
					renderGraphView.nodeTypes.add(NodeType::DescriptorSet);
				}
			}
		}
		while (!moduleNames.empty()) {
			moduleNames.pop();
			auto idx = moduleNodeIdx.pop();
			renderGraphView.nodes[idx].rect.tl -= Vec2f(20, 0);
			renderGraphView.nodes[idx].rect.br += 20;
			if (!moduleNodeIdx.empty()) {
				renderGraphView.nodes[moduleNodeIdx.last()].rect |=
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

void center_view()
{
	auto view_rect = renderGraphView.view.size();
	view_rect *= 0.8;
	Vec2f scale = renderGraphView.bounding_rect.size() / view_rect;

	float final_scale = scale.x;
	if (scale.y > scale.x) {
		final_scale = scale.y;
	} 

	renderGraphView.view *= final_scale;

	Vec2f offset =
	    renderGraphView.view.center() - renderGraphView.bounding_rect.center();
	renderGraphView.view -= offset;
}

bool begin_node_graph(GraphView &graphView)
{
	if (ImGui::Button("Recenter View")) { center_view(); }
	if (ImGui::BeginChild("Node Editor")) {
		float buttonHeight = ImGui::GetItemRectSize().x;
		ImGui::Dummy(ImGui::GetWindowSize() - Vec2f(0, buttonHeight));

		if (!graphView.initialized) {
			graphView.initialized = true;
			graphView.view        = {
                ImGui::GetWindowPos(),
                ImGui::GetWindowPos() + ImGui::GetWindowSize()};
			center_view();
		}

		Vec2f window_size   = ImGui::GetWindowSize();
		float window_aspect = window_size.x / window_size.y;
		float view_aspect   = graphView.view.aspect();

		graphView.view.br.x *= window_aspect / view_aspect;

		static bool was_pressed  = false;
		static bool dragging     = false;
		bool        was_dragging = dragging;
		bool mouseDown = ImGui::IsMouseDown(0) && ImGui::IsWindowHovered();
		bool pressed   = !was_pressed && mouseDown;
		bool released  = was_pressed && !mouseDown;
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
			auto *drawList  = ImGui::GetWindowDrawList();
			Rect  startRect = graphView.nodes[link.start].rect;
			Rect  endRect   = graphView.nodes[link.end].rect;
			Vec2f start     = startRect.center();
			Vec2f end       = endRect.center();
			if (!renderGraphView.any_node_hovered) { link.color.col_int = ~0u; }
			drawList->AddLine(graph_to_screen_coords(start, graphView.view),
			                  graph_to_screen_coords(end, graphView.view),
			                  link.color.col_int,
			                  2.f);
			link.color.col_int = ~0u;
		} else if (link.start == any_node_hovered ||
		           link.end == any_node_hovered) {
			drawList->AddLine(graph_to_screen_coords(start),
			                  graph_to_screen_coords(end),
			                  link.color.col_int,
			                  2.f);
		}

		return true;
	}
	return false;
}

void end_node_graph()
{
	ImGui::EndChild();
	ImGui::End();
}

void draw_node_graph(App &app, RenderGraph::Graph &graph, Renderer &renderer)
{
	if (!app.windows.set.contains("RenderGraph")) return;
	if (!ImGui::Begin(
	        "RenderGraph", nullptr, ImGuiWindowFlags_NoFocusOnAppearing)) {
		ImGui::End();
		return;
	}

	if (renderGraphView.nodes.empty()) {
		layout_nodes(graph);
		center_view();
	}
	if (begin_node_graph(renderGraphView)) {
		// draw_overview();
		draw_rendergraph_nodes(graph, renderer);
	}
	end_node_graph();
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
