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

void init_operation_rp(RenderGraph::RenderPassNode& rpNode,
                       App &               app,
                       RenderGraph::Graph &graph,
                       Renderer &          renderer,
                       uint32_t            operation) {
    rpNode.customDraw   = true;

    uint32_t rpIdx  = graph.renderPassNodeMap[rpNode.name];
	for(int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
		auto cmd = renderer.passes[rpIdx].beginSubCommandBuffer(i);

        rpNode.preTransitions(&graph, &renderer, i);

	    for(auto const& pIdx : rpNode.pipelines) {
			auto &pNode        = graph.pipelineNodes[pIdx];
			auto &pipeline     = renderer.graphicsPipelines[pNode.idx];

            const auto &descNode =
			    graph.descriptorSetNodes[pNode.descriptorSets[0]];
			const auto &imgNode =
			    graph.imageNodes[descNode
			                         .imageViewMeta[descNode.descriptors[0].idx]
			                         .imageIdx];
			pNode.compute_threads = (imgNode.width * imgNode.height + 64) / 64;
			pipeline.bind(cmd, 0, 0);
            cmd.pushConstants(pipeline.pipelineLayout.get(),
                              vk::ShaderStageFlagBits::eAllGraphics,
                              0,
                              sizeof(uint32_t),
                              &imgNode.levels);
            cmd.pushConstants(pipeline.pipelineLayout.get(),
                              vk::ShaderStageFlagBits::eAllGraphics,
                              sizeof(uint32_t),
                              sizeof(uint32_t),
                              &operation);

			pNode.executeCompute(&graph, &renderer, i, cmd);
		}
        rpNode.postTransitions(&graph, &renderer, i);
        cmd.end();
    }
}

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)
{
    for(int i = 0; i < graph.renderPassNodes.size(); ++i) {
        auto& rpNode = graph.renderPassNodes[i];
        if(rpNode.name.endsWith("uniform_tex_operation/rp")) {
            init_operation_rp(rpNode, app, graph, renderer, 0);
        }
    }
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
}
}
