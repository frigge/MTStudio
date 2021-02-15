#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct
{
    glm::ivec2 viewportSplit{8,8}; // currently no UI, so these values are always used.
	struct {
		glm::mat4 view;
		glm::mat4 proj;
	} viewports[256];
} settings;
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

/*void init_generation_rp(RenderGraph::Graph &graph, Renderer &renderer, uint32_t rpIdx)
{
    auto &rpNode = graph.renderPassNodes[rpIdx];

    const auto &pNode = graph.pipelineNodes[rpNode.pipelines[0]];
    const auto &descNode = graph.descriptorSetNodes[pNode.descriptorSets[0]];
    const auto &imgNode =
        graph.imageNodes[descNode.imageViewMeta[descNode.descriptors[0].idx]
            .imageIdx];

    auto &pass = renderer.passes[rpIdx];
    for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
        auto &img = graph.imageStore[imgNode.idx[i]];
        auto cmd = pass.beginSubCommandBuffer(i);
		// TODO
        cmd.end();
    }
}*/

void init_gbuffer_rp(RenderGraph::Graph &graph, Renderer &renderer, uint32_t rpIdx)
{

    auto &rpNode = graph.renderPassNodes[rpIdx];
    glm::uvec2 viewportExtent{rpNode.width / settings.viewportSplit.x, rpNode.height / settings.viewportSplit.y};

    auto &pNode = graph.pipelineNodes[rpNode.pipelines[0]];
    auto &descNode = graph.descriptorSetNodes[pNode.descriptorSets[0]];

    auto &pass = renderer.passes[rpIdx];
    for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
		{  // begin pNode.draw
			auto cmd = pass.beginSubCommandBuffer(i);
			rpNode.preTransitions(&graph, &renderer, i);

			// Record once per viewport
			for (uint32_t viewportIdx = 0;
			     viewportIdx <
			     settings.viewportSplit.x * settings.viewportSplit.y;
			     ++viewportIdx) {
				glm::uvec2 viewportIdx2d{viewportIdx % settings.viewportSplit.x, viewportIdx / settings.viewportSplit.y};
				pNode.bindDescriptorSets(&graph, &renderer, i, cmd);
				auto pipeline = pNode.getPipeline(&renderer);
				{  // begin pipeline.bind
					cmd.bindPipeline(pipeline->bindPoint, pipeline->pipeline);

					// set the viewport and the scissor
					vk::Rect2D scissor;
					scissor.setExtent({viewportExtent.x, viewportExtent.y});
					scissor.setOffset({int32_t(viewportIdx2d.x * viewportExtent.x),
                                       int32_t(viewportIdx2d.y * viewportExtent.y)});
					vk::Viewport viewport{
					    float(viewportIdx2d.x * viewportExtent.x),
                        float(viewportIdx2d.y * viewportExtent.y),
					    float(viewportExtent.x),
					    float(viewportExtent.y),
					    0.0f,
					    1.f};
					cmd.setViewport(0, {viewport});
					cmd.setScissor(0, {scissor});
				}  // end pipeline.bind
				{  // begin pNode.executeGraphics
					for (auto assetIdx : pNode.assets) {
						auto &assetNode = graph.assetNodes[assetIdx];
						pNode.bindData(&graph, &renderer, assetNode, i, cmd);

						auto &indexBufferNode =
						    graph.bufferNodes[assetNode.indexBufferIdx];
						auto &indirectBufferNode =
						    graph.bufferNodes[assetNode.indirectBufferIdx];

						if (indirectBufferNode.bufferRefs[i].vkbuffer) {
							cmd.drawIndexedIndirect(
							    indirectBufferNode.bufferRefs[i].vkbuffer,
							    0,
							    assetNode.objectCount,
							    sizeof(VkDrawIndexedIndirectCommand));
						} else if (indexBufferNode.bufferRefs[i].vkbuffer) {
							cmd.drawIndexed(
							    indexBufferNode.bufferRefs[i].size / sizeof(uint32_t),
							    1,
							    0,
							    0,
							    0);
						}
					}
                    for (uint32_t idx : pNode.descriptorSets) {
                        auto &descNode = graph.descriptorSetNodes[idx];
                        for (const auto &descriptor : descNode.descriptors) {
                            if (descriptor.type == vk::DescriptorType::eStorageBuffer) {
                                auto &bufferNode = graph.bufferNodes[descriptor.idx];
                                assert(!bufferNode.buffers.empty());
                                cmd.pipelineBarrier(
                                    vk::PipelineStageFlagBits::eBottomOfPipe,
                                    vk::PipelineStageFlagBits::eTopOfPipe,
                                    {},
                                    {vk::MemoryBarrier(vk::AccessFlagBits::eMemoryWrite,
                                                       vk::AccessFlagBits::eMemoryRead |
                                                       vk::AccessFlagBits::eMemoryWrite)},
                                    {},
                                    {});
                                // bufferNode
                                //     .buffers[std::min(size_t(i), bufferNode.buffers.size() - 1)]
                                //     .memoryBarrier(cmd);
                            }
                        }
                    }
				}  // end pNode.executeGraphics
			}
			rpNode.postTransitions(&graph, &renderer, i);
			cmd.end();
		}// end pNode.draw
	}
}

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
    if(graph.bufferNodeMap.contains("viewports")) {
        auto& viewportsBuffer = graph.getBufferNode("viewports");
		viewportsBuffer.size = sizeof(settings); // TODO capped at 16x16 atm
	}
    if(graph.renderPassNodeMap.contains("viewport_generation/rp")) {
        auto&generationPass = graph.getRenderPassNode("viewport_generation/rp");
        auto&generationPipe = graph.getPipelineNode("viewport_generation/pipe");
		generationPipe.compute_threads = 256; // TODO viewports capped at 16x16 atm
		//generationPass.customDraw = true;
    }
    if(graph.renderPassNodeMap.contains("gbuffer/gbuffer")) {
        auto&gbufferPass = graph.renderPassNodes[graph.renderPassNodeMap["gbuffer/gbuffer"]];
		gbufferPass.customDraw = true;
    }
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	static bool initialized = false;
    if (!initialized) {
        initialized = true;
        for (uint32_t i = 0; i < graph.renderPassNodes.size(); ++i) {
            const auto &rpNode = graph.renderPassNodes[i];
            if (rpNode.name.endsWith("viewport_generation/rp")) {
                //init_generation_rp(graph, renderer, i);
            }
            if (rpNode.name.endsWith("gbuffer")) {
                init_gbuffer_rp(graph, renderer, i);
            }
        }
    }
	{
		auto &       settingsBufferNode = graph.getBufferNode("viewports");
		BufferMapper settingsMapper(settingsBufferNode.buffers[0]);
		std::memcpy(settingsMapper.data, &settings, sizeof(settings));
	}
}
}
