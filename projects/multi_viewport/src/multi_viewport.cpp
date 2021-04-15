#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"
#include "list.h"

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
	String gbuffer_path{"gbuffer"};
} host_settings;

struct
{
	glm::vec2 gridSize{1,1};
	float fovOverride{0};
} genSettings;

}  // namespace

#define MAX_DEV_VIEWPORTS 16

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

void init_viewports_and_scissors(RenderGraph::Graph &graph,
                                 Renderer &          renderer,
                                 const char *        rpName)
{
	uint32_t rpIdx = graph.renderPassNodeMap[rpName];
	auto& rpNode = graph.renderPassNodes[rpIdx];
	auto &pass = renderer.passes[rpIdx];

	uint32_t numViewports = settings.viewportCount.x * settings.viewportCount.y;
	auto     viewports    = Array<vk::Viewport>();
	auto     scissors     = Array<vk::Rect2D>();
	viewports.resize(numViewports);
	scissors.resize(numViewports);

	for (auto &node : graph.pipelineNodes) {
		if (node.name.endsWith("viewport_generation/pipe")) {
			node.compute_threads = numViewports + 64;
		}
	}

	// Generate viewports
	glm::uvec2 viewportExtent{pass.width / settings.viewportCount.x,
	                          pass.height / settings.viewportCount.y};
	uint32_t viewportIdx = 0;
	for(uint32_t y = 0; y < settings.viewportCount.y; y++) {
		for(uint32_t x = 0; x < settings.viewportCount.x; x++) {
            scissors[viewportIdx] =
                vk::Rect2D({int32_t(x * viewportExtent.x),
                            int32_t(y * viewportExtent.y)},
                           {viewportExtent.x, viewportExtent.y});

            viewports[viewportIdx] =
                vk::Viewport{float(x * viewportExtent.x),
                             float(y * viewportExtent.y),
                             float(viewportExtent.x),
                             float(viewportExtent.y),
                             0.0f,
                             1.f};
			viewportIdx++;
		}
	}
	for(uint32_t pipelineIdx : rpNode.pipelines) {
		auto &pipelineNode = graph.pipelineNodes[pipelineIdx];
	    if(pipelineNode.type == RenderGraph::PipelineType::Graphics) {
            auto& graphicsPipeline = renderer.graphicsPipelines[pipelineNode.idx];
			graphicsPipeline.scissors = scissors;
			graphicsPipeline.viewports = viewports;
		}
	}
}
// TODO duplicate code, see pipelines.cpp
void executeGraphicsPipeline(RenderGraph::PipelineNode & pipeline,
                             RenderGraph::Graph *graph,
                             Renderer *renderer,
                             uint32_t i,
                             vk::CommandBuffer cmd) {
    // Bind the descriptor sets
    pipeline.bindDescriptorSets(graph, renderer, i, cmd);

    // Bind and draw the geometry data
    for (auto assetIdx : pipeline.assets) {
        auto &assetNode = graph->assetNodes[assetIdx];
        pipeline.bindData(graph, renderer, assetNode, i, cmd);

        auto & indexBufferNode = graph->bufferNodes[assetNode.indexBufferIdx];
        auto &indexBuffer = indexBufferNode.buffers[0];

        auto &indirectBuffer = graph->bufferNodes[assetNode.indirectBufferIdx];

        if (indirectBuffer.bufferRefs[i].vkbuffer) {
            cmd.drawIndexedIndirect(indirectBuffer.bufferRefs[i].vkbuffer,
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
                       uint32_t                     i)
{
	// If we don't exceed device capabilities, use defaultDraw
	/*if(settings.viewportCount.x * settings.viewportCount.y <=
	MAX_DEV_VIEWPORTS) { rpNode.fillCommandBuffer(graph, renderer, i); return;
	}*/
	int numViewports = settings.viewportCount.x * settings.viewportCount.y;

	uint32_t renderPassIdx = graph->renderPassNodeMap[rpNode.name];
	auto &   pass          = renderer->passes[renderPassIdx];
	auto     cmd           = pass.beginSubCommandBuffer(i);
	for (uint32_t pipelineIdx : rpNode.pipelines) {
		auto &pipelineNode = graph->pipelineNodes[pipelineIdx];
		auto &pipeline     = renderer->graphicsPipelines[pipelineNode.idx];
		for (int viewportOffset = 0; viewportOffset < numViewports;
		     viewportOffset += MAX_DEV_VIEWPORTS) {
			rpNode.preTransitions(graph, renderer, i);

			pipeline.viewportOffset = viewportOffset;
			pipeline.scissorOffset  = viewportOffset;

			pipeline.numViewports = glm::min(
			    MAX_DEV_VIEWPORTS, glm::max(1, numViewports - viewportOffset));
			pipeline.numScissors = pipeline.numViewports;

			pipeline.bind(cmd, rpNode.width, rpNode.height);
			cmd.pushConstants(pipeline.pipelineLayout.get(),
			                  vk::ShaderStageFlagBits::eAllGraphics,
			                  0,
			                  sizeof(uint32_t),
			                  &pipeline.viewportOffset);
            executeGraphicsPipeline(pipelineNode, graph, renderer, i, cmd);
			for (uint32_t idx : pipelineNode.descriptorSets) {
				auto &descNode = graph->descriptorSetNodes[idx];
				for (const auto &descriptor : descNode.descriptors) {
					if (descriptor.type == vk::DescriptorType::eStorageBuffer) {
						auto &bufferNode = graph->bufferNodes[descriptor.idx];
						assert(!bufferNode.buffers.empty());
						cmd.pipelineBarrier(
						    vk::PipelineStageFlagBits::eBottomOfPipe,
						    vk::PipelineStageFlagBits::eTopOfPipe,
						    {},
						    {vk::MemoryBarrier(
						        vk::AccessFlagBits::eMemoryWrite,
						        vk::AccessFlagBits::eMemoryRead |
						            vk::AccessFlagBits::eMemoryWrite)},
						    {},
						    {});
						// bufferNode
						//     .buffers[std::min(size_t(i),
						//     bufferNode.buffers.size() - 1)]
						//     .memoryBarrier(cmd);
					}
				}
			}
			rpNode.postTransitions(graph, renderer, i);
		}
	}
	cmd.end();
}

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
	for (auto node : cfg.nodes) {
		if (node.type_string == "MultiViewport") {
			for (auto &kv : node.settings) {
				kv.value_parser.str = kv.value;
				if (kv.key == "num_viewports") {
					cfg::assert_token_type(
					    kv.value_parser,
					    cfg::peek_next_token(kv.value_parser),
					    cfg::Token::Type::Number);
					settings.viewportCount.x =
					    cfg::parse_int(parse_next_token(kv.value_parser).str);

					if (cfg::peek_next_token(kv.value_parser).type !=
					    cfg::Token::Type::Number) {
						settings.viewportCount.y = settings.viewportCount.x;
					} else {
						settings.viewportCount.y = cfg::parse_int(
						    parse_next_token(kv.value_parser).str);
					}
				} else if (kv.key == "grid_size") {
					cfg::assert_token_type(
					    kv.value_parser,
					    cfg::peek_next_token(kv.value_parser),
					    cfg::Token::Type::Number);
					genSettings.gridSize.x =
					    cfg::parse_float(parse_next_token(kv.value_parser).str);

					if (cfg::peek_next_token(kv.value_parser).type !=
					    cfg::Token::Type::Number) {
						genSettings.gridSize.y = genSettings.gridSize.x;
					} else {
						genSettings.gridSize.y = cfg::parse_float(
						    parse_next_token(kv.value_parser).str);
					}
				} else if (kv.key == "gbuffer_path") {
					host_settings.gbuffer_path = kv.value;
				} else if (kv.key == "viewport_resolution") {
					cfg::assert_token_type(
					    kv.value_parser,
					    cfg::peek_next_token(kv.value_parser),
					    cfg::Token::Type::Number);
					settings.viewportSize.x =
					    cfg::parse_int(parse_next_token(kv.value_parser).str);

					if (cfg::peek_next_token(kv.value_parser).type !=
					    cfg::Token::Type::Number) {
						settings.viewportSize.y = settings.viewportSize.x;
					} else {
						settings.viewportSize.y = cfg::parse_int(
						    parse_next_token(kv.value_parser).str);
					}
				}
			}
		}
	}

	auto &viewportsBuffer = graph.getBufferNode(
	    (host_settings.gbuffer_path + "/viewports").build().begin());
	viewportsBuffer.size =
	    sizeof(glm::ivec2) * 2 +
	    sizeof(Viewport) * settings.viewportCount.x * settings.viewportCount.y;
	viewportsBuffer.per_swapchain_image = true;

	auto &viewportGenBuffer = graph.getBufferNode(
	    (host_settings.gbuffer_path + "/viewport_setup").build());
	viewportGenBuffer.size                = sizeof(genSettings);
	viewportGenBuffer.per_swapchain_image = true;

	auto &gbufferPass =
	    graph.renderPassNodes
	        [graph.renderPassNodeMap[(host_settings.gbuffer_path + "/gbuffer")
	                                     .build()]];
    gbufferPass.inherit_swapchain_resolution = false;
    gbufferPass.width = settings.viewportCount.x * settings.viewportSize.x;
    gbufferPass.height = settings.viewportCount.y * settings.viewportSize.y;
}

void recreateViewportBuffer(RenderGraph::BufferNode & viewportBuffer,
	                        RenderGraph::Graph & graph,
	                        Renderer * renderer,
	                        uint32_t size)
{
	viewportBuffer.size = size;

	for (size_t i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
		VkFlags memoryProperties = HostVisible::flags;
		viewportBuffer.buffers[i] =
		    Buffer(VmaVulkanAllocation{renderer->ctx.vma_allocator},
		           viewportBuffer.size,
		           vk::BufferUsageFlags(viewportBuffer.usage),
		           memoryProperties,
		           true);
#ifdef DEBUG
		vk::DebugUtilsObjectNameInfoEXT objectNameInfo(
            vk::ObjectType::eBuffer,
            (uint64_t)VkBuffer(viewportBuffer.buffers[i].ref.vkbuffer),
            viewportBuffer.name.begin());
        renderer->ctx.dev.setDebugUtilsObjectNameEXT(objectNameInfo,
                                                     renderer->ctx.dldi);
#endif

        viewportBuffer.bufferRefs[i] = viewportBuffer.buffers[i].ref;
	}

	uint32_t viewportBufferIdx = graph.bufferNodeMap[viewportBuffer.name];

	for (auto &descriptorSetNode : graph.descriptorSetNodes) {
		bool  updateSet     = false;
		auto &descriptorSet = renderer->descriptorSets[descriptorSetNode.idx];
		for (uint32_t descriptorIdx = 0;
		     descriptorIdx < descriptorSet.descriptors.size();
		     descriptorIdx++) {
			auto &descriptor = descriptorSet.descriptors[descriptorIdx];
			if (descriptor.type == vk::DescriptorType::eStorageBuffer) {
				if (descriptorSetNode.descriptors[descriptorIdx].idx ==
				    viewportBufferIdx) {
					for (int i = 0; i < viewportBuffer.bufferRefs.size(); i++) {
						descriptorSet.buffers[descriptor.first + i] =
						    viewportBuffer.bufferRefs[i];
					}
					updateSet = true;
				}
			}
		}
		if (updateSet) { descriptorSet.updateDescriptorSets(renderer->ctx); }
	}
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
    static bool initialized = false;
    ImGui::Begin("Properties");
    if (ImGui::CollapsingHeader("Multi Viewport")) {
		auto &gbufferPass = graph.getRenderPassNode(
		    (host_settings.gbuffer_path + "/gbuffer").build());
		if (ImGui::InputInt2(
		        "Split", reinterpret_cast<int *>(&settings.viewportCount))) {
			settings.viewportCount = glm::clamp(
			    settings.viewportCount, glm::ivec2(1), glm::ivec2(128));
			settings.viewportSize =
			    glm::ivec2(gbufferPass.width, gbufferPass.height) /
			    settings.viewportCount;
			initialized = false;
		}
		ImGui::DragFloat2("Grid Size", reinterpret_cast<float*>(&genSettings.gridSize));
		ImGui::DragFloat("FOV override", &genSettings.fovOverride, 1, 0, 179);
		ImGui::LabelText("Viewport Res", "%ix%i px", settings.viewportSize.x, settings.viewportSize.y);
	    ImGui::Separator();
	}
    ImGui::End();

	auto &settingsBufferNode = graph.getBufferNode(
	    (host_settings.gbuffer_path + "/viewports").build());
	if (!initialized) {
		initialized = true;

		for (uint32_t rpIdx = 0; rpIdx < graph.renderPassNodes.size();
		     ++rpIdx) {
			auto &rpNode = graph.renderPassNodes[rpIdx];
			if (rpNode.name.endsWith("gbuffer")) {
				renderer.ctx.dev.waitIdle();
				init_viewports_and_scissors(
				    graph, renderer, rpNode.name.begin());
				uint32_t requiredSize =
				    sizeof(glm::ivec2) * 2 + sizeof(Viewport) *
				                                 settings.viewportCount.x *
				                                 settings.viewportCount.y;
				if (settingsBufferNode.size < requiredSize ||
				    settingsBufferNode.size >= 2 * requiredSize) {
					recreateViewportBuffer(
					    settingsBufferNode, graph, &renderer, requiredSize);
				}
				for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
					fillCommandBuffer(rpNode, &graph, &renderer, i);
					// TODO should these remain hardcoded?
					// maybe. Maybe we should come up with a generalized way of
					// passing those parameters to the modules.
					// E.g. in the .scn file, with sane defaults.
					// graph.getRenderPassNode("deferred_compute/rp")
					//     .fillCommandBuffer(&graph, &renderer, i);

                    { // Mark the RenderPass as uninitialized.
                        auto &pipelinesModule = app.experiments[app.experimentMap["pipelines"]];
                        auto &rpInitialized = cast<Array<bool>>(pipelinesModule.settings[0]);
                        rpInitialized[graph.renderPassNodeMap[(host_settings.gbuffer_path + "/viewport_generation/rp").build()]] = false;
                    }
				}
			}
		}
	}
	{
		BufferMapper settingsMapper(settingsBufferNode.buffers[idx]);
		std::memcpy(settingsMapper.data, &settings, sizeof(settings));
	}
    {
		auto &genSettingsNode = graph.getBufferNode(
		    (host_settings.gbuffer_path + "/viewport_setup").build());
		BufferMapper settingsMapper(genSettingsNode.buffers[idx]);
		std::memcpy(settingsMapper.data, &genSettings, sizeof(genSettings));
	}
}

}
