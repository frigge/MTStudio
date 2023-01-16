#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"
#include "list.h"

#ifdef MAX_DEV_VIEWPORTS
#undef MAX_DEV_VIEWPORTS
#endif

#define MAX_DEV_VIEWPORTS 16
#define MAX_TOTAL_VIEWPORTS (1 << 16)

namespace
{
struct Viewport
{
	glm::mat4 view;
	glm::mat4 proj;
};

struct GPUSettings
{
	glm::ivec2 viewportCount{4, 4};
	glm::ivec2 viewportSize{256, 256};
	glm::vec2  gridSize{1, 1};
};

struct MultiviewSettings {
	String rpName{"gbuffer"};
	GPUSettings gpu;
	bool initialized = false;
};

ordered_hashmap<String, MultiviewSettings> settingsMap;

void executeGraphicsPipeline(RenderGraph::PipelineNode &pipeline,
                             RenderGraph::Graph        *graph,
                             Renderer                  *renderer,
                             uint32_t                   frame_idx,
                             vk::CommandBuffer          cmd,
                             const String              &moduleName)
{
	pipeline.bindDescriptorSets(graph, renderer, frame_idx, cmd);

	for (auto assetIdx : pipeline.assets) {
		auto &assetNode = graph->assetNodes[assetIdx];
		assetNode.bindAttributes(graph, renderer, frame_idx, cmd);

		auto &indexBufferNode = graph->bufferNodes[assetNode.indexBufferIdx];
		auto &indexBuffer     = indexBufferNode.buffers[0];

		auto &indirectBufferNode =
		    graph->bufferNodes[assetNode.indirectBufferIdx];
		// auto &multiviewIndirectBufferNode =
		//     graph->getBufferNode((moduleName +
		//     "/multiview_indirect").build());

		// TODO need to change this to use the scene graph as well
		size_t command_size = sizeof(VkDrawIndexedIndirectCommand);
		size_t num_objects =
		    indirectBufferNode.bufferRefs[frame_idx].size / command_size;
		assert(num_objects == assetNode.maxObjectCount);
		if (indirectBufferNode.bufferRefs[frame_idx].vkbuffer) {
			cmd.drawIndexedIndirect(
			    indirectBufferNode.bufferRefs[frame_idx].vkbuffer,
			    0,
			    assetNode.maxObjectCount,
			    command_size);
		} else if (indexBuffer.ref.vkbuffer) {
			cmd.drawIndexed(
			    indexBuffer.ref.size / sizeof(uint32_t), 1, 0, 0, 0);
		}
	}
}

void fillCommandBuffer(RenderGraph::RenderPassNode &rpNode,
                       RenderGraph::Graph          *graph,
                       Renderer                    *renderer,
                       uint32_t                     idx,
                       const String                &moduleName,
                       const MultiviewSettings     &settings)
{
	int numViewports =
	    settings.gpu.viewportCount.x * settings.gpu.viewportCount.y;

	uint32_t renderPassIdx = graph->renderPassNodeMap[rpNode.name];
	auto &   pass          = renderer->passes[renderPassIdx];
	auto     cmd           = pass.beginSubCommandBuffer(idx);

	glm::uvec2 viewportExtent{pass.width / settings.gpu.viewportCount.x,
	                          pass.height / settings.gpu.viewportCount.y};
	// rpNode.preTransitions(graph, renderer, idx);
	for (uint32_t pipelineIdx : rpNode.pipelines) {
		auto &pipelineNode = graph->pipelineNodes[pipelineIdx];
		auto &pipeline     = renderer->graphicsPipelines[pipelineNode.idx];
		for (int viewportOffset = 0; viewportOffset < numViewports;
		     viewportOffset += MAX_DEV_VIEWPORTS) {
		// int viewportOffset = 0; {

			uint32_t viewportCnt =
			    std::min(MAX_DEV_VIEWPORTS, numViewports - viewportOffset);

			pipeline.viewportCnt = viewportCnt;

			for (int i = 0; i < viewportCnt; ++i) {
				uint32_t viewportIdx = viewportOffset + i;
				uint32_t x = viewportIdx % settings.gpu.viewportCount.x;
				uint32_t y = viewportIdx / settings.gpu.viewportCount.x;
				pipeline.scissors[i] =
				    vk::Rect2D({int32_t(x * viewportExtent.x),
				                int32_t(y * viewportExtent.y)},
				               {viewportExtent.x, viewportExtent.y});

				pipeline.viewports[i] =
				    vk::Viewport{float(x * viewportExtent.x),
				                 float(y * viewportExtent.y),
				                 float(viewportExtent.x),
				                 float(viewportExtent.y),
				                 0.0f,
				                 1.f};
			}

			pipeline.bind(cmd);
			cmd.pushConstants(pipeline.pipelineLayout,
			                  vk::ShaderStageFlagBits::eAllGraphics,
			                  0,
			                  sizeof(uint32_t),
			                  &viewportOffset);
			executeGraphicsPipeline(
			    pipelineNode, graph, renderer, idx, cmd, moduleName);
			// for (uint32_t idx : pipelineNode.descriptorSets) {
			// 	auto &descNode = graph->descriptorSetNodes[idx];
			// 	for (const auto &descriptor : descNode.descriptors) {
			// 		if (descriptor.type == vk::DescriptorType::eStorageBuffer) {
			// 			auto &bufferNode = graph->bufferNodes[descriptor.idx];
			// 			assert(!bufferNode.buffers.empty());
			// 			cmd.pipelineBarrier(
			// 			    vk::PipelineStageFlagBits::eBottomOfPipe,
			// 			    vk::PipelineStageFlagBits::eTopOfPipe,
			// 			    {},
			// 			    {vk::MemoryBarrier(
			// 			        vk::AccessFlagBits::eMemoryWrite,
			// 			        vk::AccessFlagBits::eMemoryRead |
			// 			            vk::AccessFlagBits::eMemoryWrite)},
			// 			    {},
			// 			    {});
			// 		}
			// 	}
			// }
		}
	}
	// rpNode.postTransitions(graph, renderer, idx);
	CHECK_VK_ERROR(cmd.end());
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
	for (auto node : cfg.nodes) {
		if (node.type_string != "MultiViewport") continue;

		MultiviewSettings settings;
		if (settingsMap.contains(node.name)) {
			settings = settingsMap.get(node.name);
		}

		for (auto &kv : node.settings.list) {
			kv.value_parser.str = kv.value;
			if (kv.key == "num_viewports") {
				cfg::assert_token_type(kv.value_parser,
				                       cfg::peek_next_token(kv.value_parser),
				                       cfg::Token::Type::Number);
				settings.gpu.viewportCount = glm::ivec2(
				    cfg::parse_int(parse_next_token(kv.value_parser).str));
				if (cfg::peek_next_token(kv.value_parser).type ==
				    cfg::Token::Type::Number) {
					settings.gpu.viewportCount.y =
					    cfg::parse_int(parse_next_token(kv.value_parser).str);
				}
			} else if (kv.key == "grid_size") {
				cfg::assert_token_type(kv.value_parser,
				                       cfg::peek_next_token(kv.value_parser),
				                       cfg::Token::Type::Number);

				auto nextToken      = parse_next_token(kv.value_parser);
				settings.gpu.gridSize.x = cfg::parse_float(nextToken.str);
				settings.gpu.gridSize.y = settings.gpu.gridSize.x;

				if (cfg::peek_next_token(kv.value_parser).type ==
				    cfg::Token::Type::Number) {
					auto nextToken      = parse_next_token(kv.value_parser);
					settings.gpu.gridSize.y = cfg::parse_float(nextToken.str);
				}
			} else if (kv.key == "pass") {
				settings.rpName = kv.value;
			}
		}

		settingsMap.insert(node.name, settings);
	}

	for (int i = 0; i < settingsMap.list.size(); ++i) {
		auto &viewportsBuffer =
		    graph.getBufferNode((settingsMap.keys[i] + "/viewports").build());
		viewportsBuffer.size =
		    sizeof(GPUSettings) + sizeof(Viewport) * MAX_TOTAL_VIEWPORTS;
	}
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	ImGui::Begin("Properties");
	const auto &cam = app.cameras[app.scenes.sub(app.active_scene).camIdx];
	if (ImGui::CollapsingHeader("Multi Viewport")) {
		for (int i = 0; i < settingsMap.list.size(); ++i) {
			ImGui::Text("%s:", settingsMap.keys[i].begin());
			auto &settings = settingsMap.list[i];
			if (ImGui::InputInt2("Split", (int *)&settings.gpu.viewportCount)) {
				settings.gpu.viewportCount = glm::clamp(
				    settings.gpu.viewportCount, glm::ivec2(1), glm::ivec2(128));
				settings.initialized = false;
			}
			settings.gpu.viewportSize = cam.res / settings.gpu.viewportCount;
			ImGui::DragFloat2("Grid Size", (float *)&settings.gpu.gridSize);
			ImGui::LabelText("Viewport Res",
			                 "%ix%i px",
			                 settings.gpu.viewportSize.x,
			                 settings.gpu.viewportSize.y);
		}
	}
	ImGui::End();

	for (int i = 0; i < settingsMap.list.size(); ++i) {
		String moduleName = settingsMap.keys[i];
		auto &settings = settingsMap.list[i];
		auto  &settingsBufferNode =
		    graph.getBufferNode((moduleName + "/viewports").build());

		if (!settings.initialized) {
			settings.initialized = true;
			renderer.waitIdle();

			auto &pNode = graph.getPipelineNode(
			    (moduleName + "/viewport_generation/pipe").build());
			pNode.compute_threads =
			    settings.gpu.viewportCount.x * settings.gpu.viewportCount.y +
			    64;
			String rpNodeName = (moduleName + "/" + settings.rpName).build();
			if (graph.renderPassNodeMap.contains(rpNodeName)) {
				auto &rpNode =
				    graph.renderPassNodes[graph.renderPassNodeMap[rpNodeName]];

				// we need to copy the indirect Buffer
				for (uint32_t &pNodeIdx : rpNode.pipelines) {
					const auto &pNode = graph.pipelineNodes[pNodeIdx];
					for (uint32_t assetNodeIdx : pNode.assets) {
						const auto &assetNode = graph.assetNodes[assetNodeIdx];
						auto       &indirectBufferNode =
						    graph.bufferNodes[assetNode.indirectBufferIdx];
						// auto &multiviewIndirectBufferNode = graph.getBufferNode(
						//     (moduleName + "/multiview_indirect").build());

						// if (multiviewIndirectBufferNode.buffers.empty()) {
						// 	multiviewIndirectBufferNode.usage =
						// 	    indirectBufferNode.usage;
						// 	multiviewIndirectBufferNode.size =
						// 	    indirectBufferNode.size;
						// 	multiviewIndirectBufferNode.create(&graph,
						// 	                                   &renderer);
						// }
						{
							// BufferMapper originalBufferMapper(
							//     indirectBufferNode.buffers[0]);
							// BufferMapper copyBufferMapper(
							//     multiviewIndirectBufferNode.buffers[0]);

							// auto *originalData =
							//     (VkDrawIndexedIndirectCommand *)
							//         originalBufferMapper.data;
							// auto *copyData = (VkDrawIndexedIndirectCommand *)
							//                      copyBufferMapper.data;

							// for (int i = 0; i < assetNode.maxObjectCount; ++i) {
							// 	copyData[i]               = originalData[i];
							// 	copyData[i].instanceCount = MAX_DEV_VIEWPORTS;
							// }
						}
					}
				}
				for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
					fillCommandBuffer(
					    rpNode, &graph, &renderer, i, moduleName, settings);
				}
			}
		}
		{
			BufferMapper settingsMapper(settingsBufferNode.buffers[0]);
			std::memcpy(
			    settingsMapper.data, &settings.gpu, sizeof(settings.gpu));
		}
	}
}
}
