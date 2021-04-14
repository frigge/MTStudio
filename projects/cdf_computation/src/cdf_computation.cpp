#include "rendergraph.h"
#include "defer.h"
#include "scene_config.h"
#include "scene_config_parser.h"

#include "cdf_computation.h"

using namespace RenderGraph;

void compute_cdf_2d(Graph &graph, Renderer &renderer, uint32_t cdfVIdx)
{
	auto &   cdfvRenderPassNode = graph.renderPassNodes[cdfVIdx];
	uint32_t cdfUIdx            = cdfvRenderPassNode.dependencies[0];
	auto &   cdfuRenderPassNode = graph.renderPassNodes[cdfUIdx];

	auto &pipelineNode =
	    graph.pipelineNodes[cdfuRenderPassNode.pipelines[0]];
	const auto &descriptorSetNode =
	    graph.descriptorSetNodes[pipelineNode.descriptorSets[0]];
	uint32_t tmpIdx =
	    descriptorSetNode.imageViewMeta[descriptorSetNode.descriptors[1].idx]
	        .imageIdx;
	uint32_t dstIdx =
	    descriptorSetNode.imageViewMeta[descriptorSetNode.descriptors[2].idx]
	        .imageIdx;
	ImageNode &dstImageNode = graph.imageNodes[dstIdx];
	ImageNode &tmpImageNode = graph.imageNodes[tmpIdx];
	uint32_t threadCnt = dstImageNode.width * dstImageNode.height + 64;
	pipelineNode.compute_threads = threadCnt;

	for (uint32_t idx = 0; idx < renderer.MAX_FRAMES_IN_FLIGHT; ++idx) {
		auto & dstImage = graph.imageStore[dstImageNode.idx[idx]];
		auto & tmpImage = graph.imageStore[tmpImageNode.idx[idx]];
		String str;

		{
			auto &cdfPipelineNode =
			    graph.pipelineNodes[cdfuRenderPassNode.pipelines[0]];
			auto &cdfRenderPass = renderer.passes[cdfUIdx];
			auto     cmd = cdfRenderPass.beginSubCommandBuffer(idx);
			Deferred destroy_cmd([&cmd]() { cmd.end(); });

			cdfuRenderPassNode.preTransitions(&graph, &renderer, idx);

			auto &   pipeline  = renderer.computePipelines[cdfPipelineNode.idx];
			pipeline.bind(cmd);
			cdfPipelineNode.bindDescriptorSets(&graph, &renderer, idx, cmd);

			for (uint32_t i = 0; i < uint32_t(ceil(log2f(float(dstImage.width)))); ++i) {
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

			uint32_t threadCnt = dstImage.width + 64;
			cdfPipelineNode.compute_threads = threadCnt;
			auto &cdfRenderPass = renderer.passes[cdfVIdx];
			auto     cmd = cdfRenderPass.beginSubCommandBuffer(idx);
			Deferred destroy_cmd([&cmd]() { cmd.end(); });

			auto &   pipeline  = renderer.computePipelines[cdfPipelineNode.idx];
			pipeline.bind(cmd);
			cdfPipelineNode.bindDescriptorSets(&graph, &renderer, 0, cmd);

			for (uint32_t i = 0; i < uint32_t(ceil(log2f(float(dstImage.width)))); ++i) {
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

void init_cdf_computation_commandbuffers(App &app, Graph &graph, Renderer &renderer)
{
    auto &experiment = app.experiments[app.experimentMap["pipelines"]];
    auto &initialized = cast<Array<bool>>(experiment.settings[0]);

	for (int i = 0; i < graph.renderPassNodes.size(); ++i) {
		if (graph.renderPassNodes[i].name.contains("cdf_v/rp")) {
		    initialized[i] = true;
		    initialized[graph.renderPassNodes[i].dependencies[0]] = true;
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
	for (int i = 0; i < graph.renderPassNodes.size(); ++i) {
		if (graph.renderPassNodes[i].name.endsWith("cdf_v/rp")) {
			auto &   cdfvRenderPassNode = graph.renderPassNodes[i];
			uint32_t cdfUIdx            = cdfvRenderPassNode.dependencies[0];
			auto &   cdfuRenderPassNode = graph.renderPassNodes[cdfUIdx];

			auto &pipelineNode =
			    graph.pipelineNodes[cdfuRenderPassNode.pipelines[0]];
			const auto &descriptorSetNode =
			    graph.descriptorSetNodes[pipelineNode.descriptorSets[0]];
			uint32_t pdfIdx =
			    descriptorSetNode
			        .imageViewMeta[descriptorSetNode.descriptors[0].idx]
			        .imageIdx;
			uint32_t tmpIdx =
			    descriptorSetNode
			        .imageViewMeta[descriptorSetNode.descriptors[1].idx]
			        .imageIdx;
			uint32_t cdfIdx =
			    descriptorSetNode
			        .imageViewMeta[descriptorSetNode.descriptors[2].idx]
			        .imageIdx;
			ImageNode &pdfImageNode = graph.imageNodes[pdfIdx];
			ImageNode &cdfImageNode = graph.imageNodes[cdfIdx];
			ImageNode &tmpImageNode = graph.imageNodes[tmpIdx];

			cdfImageNode.width  = pdfImageNode.width;
			cdfImageNode.height = pdfImageNode.height + 1;
			tmpImageNode.width  = pdfImageNode.width;
			tmpImageNode.height = pdfImageNode.height + 1;
		}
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
		init_cdf_computation_commandbuffers(app, graph, renderer);
	}
}
}
