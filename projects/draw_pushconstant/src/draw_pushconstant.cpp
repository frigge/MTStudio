#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct
{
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

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	static bool initialized[] = {false, false};

	if (!initialized[idx]) {
	    if(idx == 0) {
            auto &experiment = app.experiments[app.experimentMap["pipelines"]];
            auto &rpInitialized = cast<Array<bool>>(experiment.settings[0]);
            for (uint32_t rpIdx = 0; rpIdx < graph.renderPassNodes.size(); ++rpIdx) {
                auto &rpNode = graph.renderPassNodes[rpIdx];
                for (auto &pipelineIdx : rpNode.pipelines) {
                    auto &pipelineNode = graph.pipelineNodes[pipelineIdx];
                    if (pipelineNode.type == RenderGraph::PipelineType::Graphics) {
                        rpInitialized[rpIdx] = true;
                        break;
                    }
                }
            }
	    }
		initialized[idx] = true;

		for (int rpIdx = 0; rpIdx < graph.renderPassNodes.size(); ++rpIdx) {
			auto &rpNode = graph.renderPassNodes[rpIdx];
			bool isGraphicsPass = false;
			for (auto &pipelineIdx : rpNode.pipelines) {
				auto &pipelineNode = graph.pipelineNodes[pipelineIdx];
				if (pipelineNode.type == RenderGraph::PipelineType::Graphics) {
					isGraphicsPass = true;
				}
			}
			if (isGraphicsPass) {
				auto &pass = renderer.passes[rpIdx];
				auto cmd = pass.beginSubCommandBuffer(idx);
				rpNode.preTransitions(&graph, &renderer, idx);
				for (uint32_t pipelineIdx : rpNode.pipelines) {
					auto &pipelineNode = graph.pipelineNodes[pipelineIdx];
					auto &pipeline = renderer.graphicsPipelines[pipelineNode.idx];

					if (!pipelineNode.enabled) return;
					pipeline.bind(cmd, rpNode.width, rpNode.height);
					int objIdx = 0;

					pipelineNode.bindDescriptorSets(&graph, &renderer, idx, cmd);
					for (auto assetIdx : pipelineNode.assets) {
						auto &assetNode = graph.assetNodes[assetIdx];
						pipelineNode.bindData(&graph, &renderer, assetNode, idx, cmd);

						auto &indexBufferNode =
						    graph.bufferNodes[assetNode.indexBufferIdx];
						auto &indexBuffer = indexBufferNode.buffers[idx];

						auto &indirectBuffer =
						    graph.bufferNodes[assetNode.indirectBufferIdx];

						BufferMapper indirectMapper(indirectBuffer.buffers[0]);
						auto *       indirectData =
						    (VkDrawIndexedIndirectCommand *)indirectMapper.data;
						for (uint32_t objIdx = 0;
						     objIdx < assetNode.objectCount;
						     ++objIdx) {
							cmd.pushConstants(*pipeline.pipelineLayout,
							                  vk::ShaderStageFlagBits::eVertex,
							                  0,
							                  sizeof(uint32_t),
							                  &objIdx);
							if (indexBuffer.ref.vkbuffer) {
								cmd.drawIndexed(indirectData[objIdx].indexCount,
								                1,
								                indirectData[objIdx].firstIndex,
								                0,
								                0);
							}
						}
					}

					for (uint32_t descIdx : pipelineNode.descriptorSets) {
						auto &descNode = graph.descriptorSetNodes[descIdx];
						for (const auto &descriptor : descNode.descriptors) {
							if (descriptor.type ==
							    vk::DescriptorType::eStorageBuffer) {
								auto &bufferNode =
								    graph.bufferNodes[descriptor.idx];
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
				}
				rpNode.postTransitions(&graph, &renderer, idx);
				cmd.end();
			}
		}
	}
}
}
