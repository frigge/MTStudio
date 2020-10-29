#include "rendergraph.h"
#include "defer.h"
#include "scene_config.h"
#include "scene_config_parser.h"

#include "cdf_computation.h"

void compute_cdf_2d(RenderGraph::Graph &graph,
                    Renderer &          renderer,
                    uint32_t            cdfVIdx)
{
	auto &   cdfvRenderPassNode = graph.renderPassNodes[cdfVIdx];
	uint32_t cdfUIdx            = cdfvRenderPassNode.dependencies[0];
	auto &   cdfuRenderPassNode = graph.renderPassNodes[cdfUIdx];

	const auto &pipelineNode =
	    graph.pipelineNodes[cdfuRenderPassNode.pipelines[0]];
	const auto &descriptorSetNode =
	    graph.descriptorSetNodes[pipelineNode.descriptorSets[0]];
	uint32_t tmpIdx =
	    descriptorSetNode.imageViewMeta[descriptorSetNode.descriptors[1].idx]
	        .imageIdx;
	uint32_t dstIdx =
	    descriptorSetNode.imageViewMeta[descriptorSetNode.descriptors[2].idx]
	        .imageIdx;
	RenderGraph::ImageNode &dstImageNode = graph.imageNodes[dstIdx];
	RenderGraph::ImageNode &tmpImageNode = graph.imageNodes[tmpIdx];
	for (uint32_t idx = 0; idx < renderer.MAX_FRAMES_IN_FLIGHT; ++idx) {
		auto & dstImage = graph.imageStore[dstImageNode.idx[idx]];
		auto & tmpImage = graph.imageStore[tmpImageNode.idx[idx]];
		String str;

		{
			auto &cdfPipelineNode =
			    graph.pipelineNodes[cdfuRenderPassNode.pipelines[0]];
			auto &cdfRenderPass = renderer.passes[cdfUIdx];
			cdfuRenderPassNode.customDraw =
			    [](RenderGraph::Graph *, Renderer *, uint32_t) {};
			auto     cmd = cdfRenderPass.beginSubCommandBuffer(idx);
			Deferred destroy_cmd([&cmd]() { cmd.end(); });

			cdfuRenderPassNode.preTransitions(&graph, &renderer, idx);

			uint32_t threadCnt = dstImage.width * dstImage.height + 64;
			auto &   pipeline  = renderer.computePipelines[cdfPipelineNode.idx];
			pipeline.bind(cmd);
			cdfPipelineNode.bindDescriptorSets(&graph, &renderer, idx, cmd);

			for (uint32_t i = 0; i < ceil(log2(double(dstImage.width))); ++i) {
				copy_image(cmd,
				           dstImage.image,
				           tmpImage.image,
				           dstImage.width,
				           dstImage.height,
				           vk::ImageLayout::eGeneral);
				cmd.pushConstants(*pipeline.pipelineLayout,
				                  vk::ShaderStageFlagBits::eCompute,
				                  0,
				                  sizeof(uint32_t),
				                  &i);
				cmd.dispatch(threadCnt / 64, 1, 1);
			}
		}
		{
			auto &cdfPipelineNode =
			    graph.pipelineNodes[cdfvRenderPassNode.pipelines[0]];
			auto &cdfRenderPass = renderer.passes[cdfVIdx];
			cdfvRenderPassNode.customDraw =
			    [](RenderGraph::Graph *, Renderer *, uint32_t) {};

			auto     cmd = cdfRenderPass.beginSubCommandBuffer(idx);
			Deferred destroy_cmd([&cmd]() { cmd.end(); });

			uint32_t threadCnt = dstImage.width + 64;
			auto &   pipeline  = renderer.computePipelines[cdfPipelineNode.idx];
			pipeline.bind(cmd);
			cdfPipelineNode.bindDescriptorSets(&graph, &renderer, 0, cmd);

			for (uint32_t i = 0; i < ceil(log2(double(dstImage.height - 1))); ++i) {
				copy_image(cmd,
				           dstImage.image,
				           tmpImage.image,
				           dstImage.width,
				           dstImage.height,
				           vk::ImageLayout::eGeneral);
				cmd.pushConstants(*pipeline.pipelineLayout,
				                  vk::ShaderStageFlagBits::eCompute,
				                  0,
				                  sizeof(uint32_t),
				                  &i);
				cmd.dispatch(threadCnt / 64, 1, 1);
			}
			cdfvRenderPassNode.postTransitions(&graph, &renderer, idx);
		}
	}
}

void init_cdf_computation_commandbuffers(RenderGraph::Graph &graph, Renderer &renderer)
{
	for (int i = 0; i < graph.renderPassNodes.size(); ++i) {
		if (graph.renderPassNodes[i].name.contains("cdf_v/rp")) {
			compute_cdf_2d(graph, renderer, i);
		}
	}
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
	static bool initialized = false;
	if (!initialized) {
		initialized = true;
		init_cdf_computation_commandbuffers(graph, renderer);
	}
}
}
