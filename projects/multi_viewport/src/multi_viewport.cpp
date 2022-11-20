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

struct
{
	glm::ivec2 viewportCount{4, 4};
	glm::ivec2 viewportSize{256, 256};
} settings;

struct
{
	glm::vec2 gridSize{1,1};
} genSettings;

struct HostSettings {
	String rpName{"gbuffer/gbuffer"};
} hostSettings;

void executeGraphicsPipeline(RenderGraph::PipelineNode &pipeline,
                             RenderGraph::Graph *       graph,
                             Renderer *                 renderer,
                             uint32_t                   i,
                             vk::CommandBuffer          cmd)
{
	pipeline.bindDescriptorSets(graph, renderer, i, cmd);

	for (auto assetIdx : pipeline.assets) {
		auto &assetNode = graph->assetNodes[assetIdx];
		assetNode.bindAttributes(graph, renderer, i, cmd);

		auto &indexBufferNode = graph->bufferNodes[assetNode.indexBufferIdx];
		auto &indexBuffer     = indexBufferNode.buffers[0];

		auto &indirectBufferNode =
		    graph->bufferNodes[assetNode.indirectBufferIdx];
		// auto &indirectBufferNode =
		// graph->getBufferNode("multiview_indirect");

		if (indirectBufferNode.bufferRefs[i].vkbuffer) {
			cmd.drawIndexedIndirect(indirectBufferNode.bufferRefs[i].vkbuffer,
			                        0,
			                        assetNode.objectCount,
			                        sizeof(VkDrawIndexedIndirectCommand));
		} else if (indexBuffer.ref.vkbuffer) {
			cmd.drawIndexed(
			    indexBuffer.ref.size / sizeof(uint32_t), 1, 0, 0, 0);
		}
	}
}

void fillCommandBuffer(RenderGraph::RenderPassNode &rpNode,
                       RenderGraph::Graph *         graph,
                       Renderer *                   renderer,
                       uint32_t                     idx)
{
	int numViewports = settings.viewportCount.x * settings.viewportCount.y;

	uint32_t renderPassIdx = graph->renderPassNodeMap[rpNode.name];
	auto &   pass          = renderer->passes[renderPassIdx];
	auto     cmd           = pass.beginSubCommandBuffer(idx);

	glm::uvec2 viewportExtent{pass.width / settings.viewportCount.x,
	                          pass.height / settings.viewportCount.y};
	for (uint32_t pipelineIdx : rpNode.pipelines) {
		auto &pipelineNode = graph->pipelineNodes[pipelineIdx];
		auto &pipeline     = renderer->graphicsPipelines[pipelineNode.idx];
		for (int viewportOffset = 0; viewportOffset < numViewports;
		     viewportOffset += MAX_DEV_VIEWPORTS) {
			// rpNode.preTransitions(graph, renderer, idx);

			uint32_t viewportCnt =
			    std::min(MAX_DEV_VIEWPORTS, numViewports - viewportOffset);

			pipeline.viewportCnt = viewportCnt;
			pipeline.scissorCnt = viewportCnt;

			for (int i = 0; i < viewportCnt; ++i) {
				uint32_t viewportIdx = viewportOffset + i;
				uint32_t x = viewportIdx % settings.viewportCount.x;
				uint32_t y = viewportIdx / settings.viewportCount.x;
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
			executeGraphicsPipeline(pipelineNode, graph, renderer, idx, cmd);
			for (uint32_t idx : pipelineNode.descriptorSets) {
				auto &descNode = graph->descriptorSetNodes[idx];
				for (const auto &descriptor : descNode.descriptors) {
					if (descriptor.type == vk::DescriptorType::eStorageBuffer) {
						auto &bufferNode = graph->bufferNodes[descriptor.idx];
						assert(!bufferNode.buffers.empty());
						// cmd.pipelineBarrier(
						//     vk::PipelineStageFlagBits::eBottomOfPipe,
						//     vk::PipelineStageFlagBits::eTopOfPipe,
						//     {},
						//     {vk::MemoryBarrier(
						//         vk::AccessFlagBits::eMemoryWrite,
						//         vk::AccessFlagBits::eMemoryRead |
						//             vk::AccessFlagBits::eMemoryWrite)},
						//     {},
						//     {});
					}
				}
			}
			// rpNode.postTransitions(graph, renderer, idx);
		}
	}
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
		if (node.type_string == "MultiViewport") {
			for (auto &kv : node.settings.list) {
				kv.value_parser.str = kv.value;
				if (kv.key == "num_viewports") {
					cfg::assert_token_type(
					    kv.value_parser,
					    cfg::peek_next_token(kv.value_parser),
					    cfg::Token::Type::Number);
					settings.viewportCount = glm::ivec2(
					    cfg::parse_int(parse_next_token(kv.value_parser).str));
					if (cfg::peek_next_token(kv.value_parser).type ==
					    cfg::Token::Type::Number) {
						settings.viewportCount.y = cfg::parse_int(
						    parse_next_token(kv.value_parser).str);
					}
				} else if (kv.key == "grid_size") {
					cfg::assert_token_type(
					    kv.value_parser,
					    cfg::peek_next_token(kv.value_parser),
					    cfg::Token::Type::Number);

					auto nextToken = parse_next_token(kv.value_parser);
					genSettings.gridSize.x = cfg::parse_float(nextToken.str);
					genSettings.gridSize.y = genSettings.gridSize.x;

					if (cfg::peek_next_token(kv.value_parser).type ==
					    cfg::Token::Type::Number) {
						auto nextToken = parse_next_token(kv.value_parser);
						genSettings.gridSize.y =
						    cfg::parse_float(nextToken.str);
					}
				} else if (kv.key == "pass") {
					hostSettings.rpName = kv.value;
				}
			}
		}
	}

	auto &viewportsBuffer   = graph.getBufferNode("viewports");
	auto &viewportGenBuffer = graph.getBufferNode("viewport_setup");
	viewportsBuffer.size =
	    sizeof(glm::ivec2) * 2 + sizeof(Viewport) * MAX_TOTAL_VIEWPORTS;
	viewportGenBuffer.size = sizeof(genSettings);

	auto &rpNode             = graph.getRenderPassNode(hostSettings.rpName);
	auto &pNode              = graph.pipelineNodes[rpNode.pipelines[0]];
	auto &assetNode          = graph.assetNodes[pNode.assets[0]];
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	static bool initialized = false;
	ImGui::Begin("Properties");
	const auto &cam = app.cameras[app.scenes.sub(app.active_scene).camIdx];
	if (ImGui::CollapsingHeader("Multi Viewport")) {
		if (ImGui::InputInt2("Split", (int *)&settings.viewportCount)) {
			settings.viewportCount = glm::clamp(
			    settings.viewportCount, glm::ivec2(1), glm::ivec2(128));
			initialized = false;
		}
		settings.viewportSize = cam.res / settings.viewportCount;
		ImGui::DragFloat2("Grid Size", (float *)&genSettings.gridSize);
		ImGui::LabelText("Viewport Res",
		                 "%ix%i px",
		                 settings.viewportSize.x,
		                 settings.viewportSize.y);
		ImGui::Separator();
	}
	ImGui::End();

	auto &settingsBufferNode = graph.getBufferNode("viewports");
	if (!initialized) {
		initialized = true;

		renderer.waitIdle();
		for (auto &node : graph.pipelineNodes) {
			if (node.name.endsWith("viewport_generation/pipe")) {
				node.compute_threads =
				    settings.viewportCount.x * settings.viewportCount.y + 64;
			}
		}
		if (graph.renderPassNodeMap.contains(hostSettings.rpName)) {
			auto &rpNode = graph.renderPassNodes
			                   [graph.renderPassNodeMap[hostSettings.rpName]];

			//we need to copy the indirect Buffer
			for (uint32_t &pNodeIdx : rpNode.pipelines) {
				const auto &pNode = graph.pipelineNodes[pNodeIdx];
				for (uint32_t assetNodeIdx : pNode.assets) {
					const auto &assetNode = graph.assetNodes[assetNodeIdx];
					auto       &indirectBufferNode =
					    graph.bufferNodes[assetNode.indirectBufferIdx];
					auto &multiviewIndirectBufferNode =
					    graph.getBufferNode("multiview_indirect");

					if (multiviewIndirectBufferNode.buffers.empty()) {
						multiviewIndirectBufferNode.usage =
						    indirectBufferNode.usage;
						multiviewIndirectBufferNode.size =
						    indirectBufferNode.size;
						multiviewIndirectBufferNode.create(&graph, &renderer);
					}
					{
						BufferMapper originalBufferMapper(
						    indirectBufferNode.buffers[0]);
						BufferMapper copyBufferMapper(
						    multiviewIndirectBufferNode.buffers[0]);

						auto *originalData = (VkDrawIndexedIndirectCommand *)
						                         originalBufferMapper.data;
						auto *copyData = (VkDrawIndexedIndirectCommand *)
						                     copyBufferMapper.data;

						for (int i = 0; i < assetNode.objectCount; ++i) {
							copyData[i] = originalData[i];
							copyData[i].instanceCount = MAX_DEV_VIEWPORTS;
								
						}
					}
				}
			}
			for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
				fillCommandBuffer(rpNode, &graph, &renderer, i);
			}
		}
	}
	{
		BufferMapper settingsMapper(settingsBufferNode.buffers[0]);
		std::memcpy(settingsMapper.data, &settings, sizeof(settings));
	}
	{
		auto &genSettingsNode = graph.getBufferNode("viewport_setup");
		BufferMapper settingsMapper(genSettingsNode.buffers[0]);
		std::memcpy(settingsMapper.data, &genSettings, sizeof(genSettings));
	}
}
}
