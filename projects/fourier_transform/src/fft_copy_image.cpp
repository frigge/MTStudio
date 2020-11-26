#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "vk_fft.h"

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
	auto  &copySettingsBufferNode = graph.getBufferNode("fft_copy_settings");
	copySettingsBufferNode.size = sizeof(FFTSettings);

	// for (int i = 0; i < graph.renderPassNodes.size(); ++i) {
	// 	auto &rpNode = graph.renderPassNodes[i];
	// 	if (rpNode.name.endsWith("fft_in/rp")) {
	// 		// rpNode.customDraw = true;
	// 		break;
	// 	}
	// }
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	auto &exp = app.experiments[app.experimentMap["fourier_transform"]];
	auto &settings = cast<FFTSettings>(exp.settings[0]);

	{
		BufferMapper mapper(renderer.ctx.dev,
							graph.getBufferNode("fft_copy_settings").buffers[idx]);
		std::memcpy(mapper.data, &settings, sizeof(settings));
	}

	// static bool initialized = false;
	// if (!initialized) {
	// 	initialized = true;

	// 	uint32_t rpNodeIdx = ~0u;
	// 	for (int i = 0; i < graph.renderPassNodes.size(); ++i) {
	// 		if (graph.renderPassNodes[i].name.endsWith("fft_in/rp")) break;
	// 	}

	// 	if (rpNodeIdx == ~0u) return;

	// 	auto &rpNode = graph.renderPassNodes[rpNodeIdx];
	// 	auto &pipeNode = graph.pipelineNodes[rpNode.pipelines[0]];
	// 	auto &descNode =
	// 	    graph.descriptorSetNodes[pipeNode.descriptorSets[0]];
	// 	auto &inImgNode =
	// 	    graph.imageNodes[descNode.imageViewMeta[descNode.descriptors[0].idx]
	// 	                         .imageIdx];
	// 	{
	// 		auto &ioBufferNode = graph.bufferNodes[descNode.descriptors[1].idx];
	// 		auto &pass = renderer.passes[rpNodeIdx];
	// 		for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
	// 			auto cmd = pass.beginSubCommandBuffer(i);
	// 			rpNode.preTransitions(&graph, &renderer, i);
	// 			auto &pipelineNode = graph.pipelineNodes[rpNode.pipelines[0]];
	// 			pipelineNode.execute(
	// 				&graph, &renderer, i, cmd, rpNode.width, rpNode.height);
	// 			rpNode.postTransitions(&graph, &renderer, i);
	// 			cmd.end();
	// 		}
	// 	}
	// }
}
}
