#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"


void executeGraphicsPipeline(RenderGraph::PipelineNode & pipeline,
                             RenderGraph::Graph *graph,
                             Renderer *renderer,
                             uint32_t i,
                             vk::CommandBuffer cmd,
                             uint32_t width, uint32_t height) {
    // Bind the corresponding graphics pipeline
    auto & graphicsPipeline = renderer->graphicsPipelines[pipeline.idx];
    graphicsPipeline.bind(cmd, width, height);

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

void executeComputePipeline(RenderGraph::PipelineNode & pipeline,
                             RenderGraph::Graph *graph,
                             Renderer *renderer,
                             uint32_t i,
                             vk::CommandBuffer cmd) {
    // Bind the corresponding compute pipeline
    auto & computePipeline = renderer->computePipelines[pipeline.idx];
    computePipeline.bind(cmd);

    // Bind the descriptor sets
    pipeline.bindDescriptorSets(graph, renderer, i, cmd);

    // Determine the necessary number of compute threads
    auto width  = renderer->ctx.swapchain.width;
    auto height = renderer->ctx.swapchain.height;

    uint32_t threadCnt = width * height + 64;
    if (pipeline.compute_threads > 0)
        threadCnt = pipeline.compute_threads;

    // Dispatch the determined number of threads
    cmd.dispatch(threadCnt / 64, 1, 1);

}

void executeRaytracingPipeline(RenderGraph::PipelineNode &pipeline,
                          RenderGraph::Graph* graph,
                          Renderer* renderer,
                          uint32_t i,
                          vk::CommandBuffer cmd) {
    // Bind the corresponding raytracing pipeline
    auto & rtPipeline = renderer->raytracingPipelines[pipeline.idx];
    rtPipeline.bind(cmd);

    if (!renderer->ctx.supportedDeviceExtensions.contains("VK_NV_ray_tracing"))
        return;
    pipeline.bindDescriptorSets(graph, renderer, i, cmd);

    auto width  = renderer->ctx.swapchain.width;
    auto height = renderer->ctx.swapchain.height;

    size_t stride = pipeline.shaderBindingTable.ref.size / pipeline.shaders.size();
    vk::Buffer missShader;
    vk::Buffer hitShader;

    if (pipeline.missShaderOffset) {
        missShader = pipeline.shaderBindingTable.ref.vkbuffer;
    }
    if (pipeline.hitShaderOffset) {
        hitShader = pipeline.shaderBindingTable.ref.vkbuffer;
    }

    cmd.traceRaysNV(pipeline.shaderBindingTable.ref.vkbuffer,
                    pipeline.raygenShaderOffset,
                    missShader,
                    pipeline.missShaderOffset,
                    stride,
                    hitShader,
                    pipeline.hitShaderOffset,
                    stride,
                    nullptr, //intersection shader stuff
                    0,
                    0,
                    width,
                    height,
                    1,
                    renderer->ctx.dldi);

}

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

void MT_DLL_EXPORT destruct();


void executePipeline(
        RenderGraph::PipelineNode & pNode,
        RenderGraph::Graph* graph,
        Renderer* renderer,
        uint32_t i,
        vk::CommandBuffer cmd,
        uint32_t width,
        uint32_t height) {
    if(!pNode.enabled) return;
    switch(pNode.type) {
        case RenderGraph::PipelineType::Graphics: {
            executeGraphicsPipeline(pNode, graph, renderer, i, cmd, width, height);
            break;
        }
        case RenderGraph::PipelineType::Compute: {
            executeComputePipeline(pNode, graph, renderer, i, cmd);
            break;
        }
        case RenderGraph::PipelineType::Raytracing: {
            if (!renderer->ctx.supportedDeviceExtensions.contains(
                    "VK_NV_ray_tracing"))
                return;
            executeRaytracingPipeline(pNode, graph, renderer, i, cmd);
            break;
        }
        default: break;
    }

    for (uint32_t idx : pNode.descriptorSets) {
        auto &descNode = graph->descriptorSetNodes[idx];
        for (const auto &descriptor : descNode.descriptors) {
            if (descriptor.type == vk::DescriptorType::eStorageBuffer) {
                auto &bufferNode = graph->bufferNodes[descriptor.idx];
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
            }
        }
    }
}


void recordCommandBuffer(RenderGraph::RenderPassNode & rpNode,
                         RenderGraph::Graph* graph,
                         Renderer* renderer,
                         uint32_t i) {

    uint32_t renderPassIdx = graph->renderPassNodeMap[rpNode.name];
    auto &pass = renderer->passes[renderPassIdx];

    auto cmd = pass.beginSubCommandBuffer(i);

    rpNode.preTransitions(graph, renderer, i);

    for (uint32_t pipelineIdx : rpNode.pipelines) {
        auto &pipelineNode = graph->pipelineNodes[pipelineIdx];
        executePipeline(pipelineNode, graph, renderer, i, cmd, rpNode.width, rpNode.height);
    }

    rpNode.postTransitions(graph, renderer, i);

    cmd.end();
}

Experiment* pipelinesExperiment = nullptr;

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
    auto expIdx = app.experimentMap["pipelines"];
    if (expIdx != app.experiments.size() - 1) {
        // Sanity check - we want to be last to ensure that if a commandbuffer is to be replaced, it happens before the next frame.
        fprintf(stderr,
                "WARNING: The 'pipelines' module is not the final one of this project! If this warning confuses you, that's probably wrong.\n");
    }

    auto &experiment = app.experiments[expIdx];
    pipelinesExperiment = &app.experiments[expIdx];

    if (experiment.settings.empty()) {
        experiment.settings.add(Array<bool>());
        auto &initialized = cast<Array<bool>>(experiment.settings[0]);
        initialized.resize(graph.renderPassNodes.size());
        for (int i = 0; i < initialized.size(); ++i) {
            initialized[i] = (graph.renderPassNodes[i].name == "imgui/imgui");
        }
    }
}

void destruct() {
    if (pipelinesExperiment) {
        auto &initialized = cast<Array<bool>>(pipelinesExperiment->settings[0]);

        initialized.clear();
        pipelinesExperiment->settings.clear();
    }
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
    auto &experiment = app.experiments[app.experimentMap["pipelines"]];
    auto &initialized = cast<Array<bool>>(experiment.settings[0]);

    for (uint32_t rpIdx = 0; rpIdx < initialized.size(); ++rpIdx) {
        if (!initialized[rpIdx]) {
            initialized[rpIdx] = true;
            // Sanity check to prevent
            if(graph.renderPassNodes[rpIdx].name == "imgui/imgui") continue;

            auto &rpNode = graph.renderPassNodes[rpIdx];
            //printf("[pipelines] Initializing '%s' using default method.\n", rpNode.name.begin());
            renderer.ctx.dev.waitIdle();
            for (uint32_t i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
                recordCommandBuffer(rpNode, &graph, &renderer, i);
            }
        }
    }
}

}

