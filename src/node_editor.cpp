#include "hash.h"
#include "parser_base.h"

#include "stack.h"
#include "node_editor.h"

GraphView renderGraphView;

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
	auto size = r.size();
	auto tl   = graph_to_screen_coords(r.tl, view);
	return {tl, tl + size};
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

void draw_buffer_subtree(RenderGraph::Graph            &graph,
                         const RenderGraph::BufferNode &bufferNode,
                         StringView                     filter,
                         ImGuiTreeNodeFlags             flags)
{
	if (!(filter == "" || bufferNode.name.contains(filter))) return;
	auto nodeFlags = flags;
	if (ImGui::TreeNodeEx(bufferNode.name.begin(), nodeFlags)) {
		ImGui::Text("Size %zu", bufferNode.size);
		ImGui::Text("Double Buffered: %s",
		            bufferNode.per_swapchain_image ? "ON" : "OFF");
		draw_node_include_chain(graph, ("BufferNode:" + bufferNode.name).build());
		ImGui::TreePop();
	}
}

void draw_image_subtree(RenderGraph::Graph           &graph,
                        const RenderGraph::ImageNode &imageNode,
                        StringView                    filter,
                        ImGuiTreeNodeFlags            flags)
{
	if (!(filter == "" || imageNode.name.contains(filter))) return;
	auto nodeFlags = flags;
	if (ImGui::TreeNodeEx(imageNode.name.begin(), nodeFlags)) {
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
		ImGui::Text("Width: %i Height: %i", imageNode.width, imageNode.height);
		ImGui::Text("Array Size: %i", imageNode.array_size);
		ImGui::Text("Format: %s", vk::to_string(imageNode.format).c_str());
		ImGui::Text("Double Buffered: %s",
		            imageNode.per_swapchain_image ? "ON" : "OFF");
		if (inherit_mode) {
			ImGui::Text("Inherit Resolution: %s", inherit_mode);
		}

		ImGui::Text("Usages:");
		for (auto &usage : graph.imageUsages[imageNode.idx]) {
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
			    descNode.imageViewMeta[0].imageIdx == imageNode.idx) {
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
				ImGui::Image((ImTextureID)intptr_t(i), ImVec2(width, height));
			}
		}
		draw_node_include_chain(graph, ("ImageNode:" + imageNode.name).build());
		ImGui::TreePop();
	}
}

void draw_descriptorset_subtree(RenderGraph::Graph                   &graph,
                                const RenderGraph::DescriptorSetNode &descNode,
                                StringView                            filter,
                                ImGuiTreeNodeFlags                    flags)
{
	if (!(filter == "" || descNode.name.contains(filter))) { return; }
	auto nodeFlags = flags;
	if (ImGui::TreeNodeEx(descNode.name.begin(), nodeFlags)) {
		for (const auto &desc : descNode.descriptors) {
			const char *descTypeStr;

			String descName;
			std::function<void()> descTreeFn;
			switch (desc.type) {
			case vk::DescriptorType::eStorageImage: {
				descTypeStr = "Storage Image";
				auto &imageNode =
				    graph.imageNodes[descNode.imageViewMeta[desc.idx].imageIdx];
				descName   = imageNode.name;
				descTreeFn = [&]() {
					draw_image_subtree(graph, imageNode, StringView(""), flags);
				};
				break;
			}
			case vk::DescriptorType::eCombinedImageSampler: {
				descTypeStr = "Texture";
				auto &imageNode =
				    graph.imageNodes[descNode.imageViewMeta[desc.idx].imageIdx];
				descName   = imageNode.name;
				descTreeFn = [&]() {
					draw_image_subtree(graph, imageNode, StringView(""), flags);
				};
				break;
			}
			case vk::DescriptorType::eStorageBuffer: {
				descTypeStr      = "Storage Buffer";
				auto &bufferNode = graph.bufferNodes[desc.idx];
				descName         = bufferNode.name;
				descTreeFn       = [&]() {
				    draw_buffer_subtree(graph, bufferNode, StringView(""), flags);
				};
				break;
			}
			case vk::DescriptorType::eUniformBuffer: {
				descTypeStr      = "Uniform Buffer";
				auto &bufferNode = graph.bufferNodes[desc.idx];
				descName         = bufferNode.name;
				descTreeFn       = [&]() {
				    draw_buffer_subtree(graph, bufferNode, StringView(""), flags);
				};
				break;
			}
			default: break;
			}

			ImGui::PushID(desc.idx);
			if (ImGui::TreeNodeEx("Resources",
			                      nodeFlags,
			                      "%i: %s (%s)",
			                      desc.binding,
			                      descName.begin(),
			                      descTypeStr)) {
				descTreeFn();
				ImGui::TreePop();
			}
			ImGui::PopID();
		}
		draw_node_include_chain(graph,
		                        ("DescriptorSet:" + descNode.name).build());
		ImGui::TreePop();
	}
}

void draw_pipeline_subtree(RenderGraph::Graph              &graph,
                           const RenderGraph::PipelineNode &pNode,
                           StringView                       filter,
                           ImGuiTreeNodeFlags               flags)
{
	if (!(filter == "" || pNode.name.contains(filter))) return;
	auto nodeFlags = flags;
	if (ImGui::TreeNodeEx(pNode.name.begin(), nodeFlags)) {
		switch (pNode.type) {
		case RenderGraph::PipelineType::Compute:
			ImGui::Text("Compute Pipeline");
			ImGui::Text("Compute Threads: %i", pNode.compute_threads);
			break;
		case RenderGraph::PipelineType::Graphics:
			ImGui::Text("Graphics Pipeline");
			break;
		case RenderGraph::PipelineType::Raytracing:
			ImGui::Text("Raytracing Pipeline");
			break;
		}

		ImGui::Text("Shaders:");
		for (const auto &shader : pNode.shaders) {
			const char *stageStr = nullptr;
			switch (shader.stage) {
			case vk::ShaderStageFlagBits::eVertex: stageStr = "Vertex"; break;
			case vk::ShaderStageFlagBits::eFragment: stageStr = "Fragment"; break;
			case vk::ShaderStageFlagBits::eTaskEXT: stageStr = "Task"; break;
			case vk::ShaderStageFlagBits::eMeshEXT: stageStr = "Mesh"; break;
			case vk::ShaderStageFlagBits::eCompute: stageStr = "Compute"; break;
			case vk::ShaderStageFlagBits::eMissKHR: stageStr = "Miss"; break;
			case vk::ShaderStageFlagBits::eRaygenKHR: stageStr = "Raygen"; break;
			case vk::ShaderStageFlagBits::eClosestHitKHR: stageStr = "ClosestHit"; break;
			default: break;
			}
			const auto &shaderNode = graph.shaderNodes[shader.idx];
			const char *path       = shaderNode.byteCodeFileName.begin();
			ImGui::Text("\t%s: %s", stageStr, path);
		}
		if (ImGui::TreeNodeEx("DescriptorSets", nodeFlags)) {
			for (auto &descNodeIdx : pNode.descriptorSets) {
				auto &descNode = graph.descriptorSetNodes[descNodeIdx];
				draw_descriptorset_subtree(
				    graph, descNode, StringView(""), flags);
			}
			ImGui::TreePop();
		}
		ImGui::TreePop();
	}
}

void draw_renderpass_subtree(RenderGraph::Graph                &graph,
                             const RenderGraph::RenderPassNode &rpNode,
                             StringView                         filter,
                             ImGuiTreeNodeFlags                 flags)
{
	if (!(filter == "" || rpNode.name.contains(filter))) return;
	auto nodeFlags = flags;
	if (ImGui::TreeNodeEx(rpNode.name.begin(), nodeFlags)) {
		ImGui::Text("Size: (%i, %i)", rpNode.width, rpNode.height);
		if (ImGui::TreeNodeEx("Pipelines", nodeFlags)) {
			for (auto pNodeIdx : rpNode.pipelines) {
				auto &pNode = graph.pipelineNodes[pNodeIdx];
				draw_pipeline_subtree(graph, pNode, StringView(""), flags);
			}
			ImGui::TreePop();
		}
		ImGui::TreePop();
	}
}

void draw_renderqueue_subtree(RenderGraph::Graph &graph, StringView filter, ImGuiTreeNodeFlags flags)
{
	if (ImGui::TreeNodeEx("RenderQueues", flags)) {
		for (uint32_t queueIdx = 0; queueIdx < graph.queues.size();
		     ++queueIdx) {
			const auto &queue = graph.queues[queueIdx];
			String name =
			    graph.renderPassNodes[queue.queue[queue.queue.size() - 1]].name;
			if (!(filter == "" || name.contains(filter))) continue;
			auto nodeFlags = flags;
			if (ImGui::TreeNodeEx(name.begin(), nodeFlags)) {
				for (auto &rpNodeIdx : queue.queue) {
					const auto &rpNode = graph.renderPassNodes[rpNodeIdx];
					draw_renderpass_subtree(graph, rpNode, StringView(""), flags);
				}
				ImGui::TreePop();
			}
		}
		ImGui::TreePop();
	}
}

void draw_node_graph(App &app, RenderGraph::Graph &graph, Renderer &renderer)
{
	if (!ImGui::Begin("Properties")) {
		ImGui::End();
		return;
	}

	if (ImGui::CollapsingHeader("RenderGraph")) {
		ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow |
		                           ImGuiTreeNodeFlags_OpenOnDoubleClick;

		ImGui::PushID("RenderGraph");
		static String filter;
		ImGui::InputText("Filter", filter.begin(), filter.capacity());
		filter.updateSize();
		ImGui::PopID();

		draw_renderqueue_subtree(graph, filter, flags);
		if (ImGui::TreeNodeEx("RenderPasses", flags)) {
			for (const auto &rpNode : graph.renderPassNodes) {
				draw_renderpass_subtree(graph, rpNode, filter, flags);
			}
			ImGui::TreePop();
		}

		if (ImGui::TreeNodeEx("Pipelines", flags)) {
			for (const auto &pNode : graph.pipelineNodes) {
				draw_pipeline_subtree(graph, pNode, filter, flags);
			}
			ImGui::TreePop();
		}
		if (ImGui::TreeNodeEx("DescriptorSets", flags)) {
			for (const auto &dNode : graph.descriptorSetNodes) {
				draw_descriptorset_subtree(graph, dNode, filter, flags);
			}
			ImGui::TreePop();
		}
		if (ImGui::TreeNodeEx("Buffers", flags)) {
			for (const auto &bufferNode : graph.bufferNodes) {
				draw_buffer_subtree(graph, bufferNode, filter, flags);
			}
			ImGui::TreePop();
		}
		if (ImGui::TreeNodeEx("Images", flags)) {
			for (const auto &imageNode : graph.imageNodes) {
				draw_image_subtree(graph, imageNode, filter, flags);
			}
			ImGui::TreePop();
		}
	}
	ImGui::End();
}
