#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "img_io.h"
#include "scene_config_parser.h"

namespace
{
struct Settings
{
	Array<uint32_t> rpNodeIndices;
};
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
	auto &experiment = app.experiments.get("log2_execution");

	if (experiment.settings.empty()) {
		experiment.settings.add(Settings());
	}
	auto &settings = cast<Settings>(experiment.settings[0]);

	for (const auto &node : cfg.nodes) {
		if (node.type_string != "Log2Execution") continue;

		for (auto kv : node.settings.list) {
			kv.value_parser.str = kv.value;

			if (kv.key == "pass") {
				for (kv.value_parser.str = kv.value;
				     kv.value_parser.i < kv.value.size();) {
					auto token = cfg::parse_next_token(kv.value_parser);
					String rpName(token.str);
					if (graph.renderPassNodeMap.contains(rpName)) {
						settings.rpNodeIndices.add(
						    graph.renderPassNodeMap[rpName]);
					}
				}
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
	auto &experiment = app.experiments.get("log2_execution");
	auto &settings = cast<Settings>(experiment.settings[0]);

	for (auto rpNodeIdx : settings.rpNodeIndices) {
		auto &rpNode      = graph.renderPassNodes[rpNodeIdx];
		auto &pass        = renderer.passes[rpNode.idx];
		auto &pNode       = graph.pipelineNodes[rpNode.pipelines[0]];
		auto &descNode    = graph.descriptorSetNodes[pNode.descriptorSets[0]];
		auto &imgViewMeta = descNode.imageViewMeta[descNode.descriptors[1].idx];
		auto &imgNode     = graph.imageNodes[imgViewMeta.imageIdx];

		if (!pass.commandBuffers[idx].initialized) {
			auto &img = graph.imageStore[imgNode.idx[idx]];

			auto cmd = pass.beginSubCommandBuffer(idx);
			rpNode.preTransitions(&graph, &renderer, idx);

			auto &computePipeline = renderer.computePipelines[pNode.idx];
			computePipeline.bind(cmd);
			pNode.bindDescriptorSets(&graph, &renderer, idx, cmd);
			for (int i = imgViewMeta.baseMipLevel;
			     i < (imgViewMeta.mipLevelCount - imgViewMeta.baseMipLevel);
			     ++i) {
				auto w = imgNode.width >> i;
				auto h = imgNode.height >> i;
				cmd.pushConstants(*computePipeline.pipelineLayout,
				                  vk::ShaderStageFlagBits::eCompute,
				                  0,
				                  sizeof(int),
				                  &i);
				cmd.dispatch((w * h + 64) / 64, 1, 1);

				// auto barrier = img.getMemoryBarrier(img.image, i);
				// img.memoryBarrier(cmd,
				//                   barrier,
				//                   vk::PipelineStageFlagBits::eComputeShader,
				//                   vk::PipelineStageFlagBits::eComputeShader);
			}
			rpNode.postTransitions(&graph, &renderer, idx);
			cmd.end();
		}
	}
	
}
}
