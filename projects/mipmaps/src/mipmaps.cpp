#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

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

void init_mipmapping_rp(RenderGraph::Graph &graph, Renderer &renderer, uint32_t rpIdx)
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
		img.createMipmaps(cmd, vk::Filter::eLinear, 0, img.levels);
		cmd.end();
	}
}

RenderGraph::Graph *graph_ = nullptr;

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
	for (uint32_t i = 0; i < graph.renderPassNodes.size(); ++i) {
		auto &rpNode = graph.renderPassNodes[i];
		if (rpNode.name.endsWith("mipmap")) {
			rpNode.customDraw = true;
		}
	}
	graph_ = &graph;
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
			if (rpNode.name.endsWith("mipmap")) {
				init_mipmapping_rp(graph, renderer, i);
			}
		}
	}
}
}
