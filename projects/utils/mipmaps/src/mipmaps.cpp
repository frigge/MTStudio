#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace {
struct Settings
{
	vk::Filter mipmap_filter{vk::Filter::eLinear};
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
		img.createMipmaps(cmd, settings.mipmap_filter, img.levels);
		cmd.end();
	}
}

	vk::Filter parse_filter_type(StringView str)
	{
		if (str == "linear") return vk::Filter::eLinear;
		if (str == "nearest") return vk::Filter::eNearest;
		return vk::Filter::eNearest;
	}

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
	for (const auto &node : cfg.nodes) {
		if (node.type_string != "Mipmapping") {
			continue;
		}

		for (auto kv : node.settings.list) {
			kv.value_parser.str = kv.value;

			if (kv.key == "filter") {
				settings.mipmap_filter = parse_filter_type(kv.value);
			}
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
		for (uint32_t i = 0; i < graph.renderPassNodes.size(); ++i) {
			const auto &rpNode = graph.renderPassNodes[i];
			if (rpNode.name.endsWith("mipmap")) {
				init_mipmapping_rp(graph, renderer, i);
			}
		}
	}
}
}
