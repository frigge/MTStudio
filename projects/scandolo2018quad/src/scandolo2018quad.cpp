#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct QuadData
{
	glm::vec2 pos;
	glm::vec2 size;
	float weight;
};
struct
{
	glm::vec2 offset0;
	glm::vec2 offset1;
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
	auto &apertureImageNode = graph.getImageNode("aperture");
	uint32_t compute_threads = apertureImageNode.width * apertureImageNode.height;
	graph.getPipelineNode("aperture_diffraction/pipe").compute_threads =
	    compute_threads + 64;
	graph.getPipelineNode("aperture_partitioning/pipe").compute_threads =
	    compute_threads + 64;

	auto &bufferNode = graph.getBufferNode("quad_locations");
	bufferNode.size  = compute_threads * sizeof(QuadData) + sizeof(uint32_t);
	bufferNode.create(&graph, &renderer);
	{
		BufferMapper mapper(bufferNode.buffers[0]);
		*((uint32_t *)mapper.data) = 0;
	}
	
	auto &settingsBuffer = graph.getBufferNode("settings");
	settingsBuffer.size = sizeof(settings);
	const char *name = "aperture_partitioning/rp";
	auto &rpNode      = graph.getRenderPassNode(name);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	const char *name = "aperture_partitioning/rp";
	auto &rpNode      = graph.getRenderPassNode(name);
	rpNode.enable(graph, renderer, app.commonGPUState.s == 0);
	static bool initialized = false;

	if (ImGui::Begin("Properties")) {
		if (ImGui::CollapsingHeader("Scandolo-Settings")) {
			app.reset |= ImGui::DragFloat2("Offset0", (float*)&settings.offset0);
			app.reset |= ImGui::DragFloat2("Offset1", (float*)&settings.offset0);
		}
	}
	ImGui::End();

	{
		auto &bufferNode = graph.getBufferNode("settings");
		BufferMapper mapper(bufferNode.buffers[0]);
		std::memcpy(mapper.data, &settings, sizeof(settings));
	}
			  

	if (!initialized) {
		initialized = true;
		const char *name   = "aperture_partitioning/rp";
		auto &      rpNode = graph.getRenderPassNode(name);
		auto &pass         = renderer.passes[graph.renderPassNodeMap[name]];
		for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
			auto cmd = pass.beginSubCommandBuffer(i);
			rpNode.preTransitions(&graph, &renderer, i);
			for (uint32_t pipelineIdx : rpNode.pipelines) {
				auto &pipelineNode = graph.pipelineNodes[pipelineIdx];
				auto &pipeline = renderer.computePipelines[pipelineNode.idx];
				for (uint32_t lvl = 0; lvl < 8; lvl++) {
					cmd.pushConstants(*pipeline.pipelineLayout,
					                  vk::ShaderStageFlagBits::eCompute,
					                  0,
					                  sizeof(uint32_t),
					                  &lvl);
                    pipeline.bind(cmd);

                    // Bind the descriptor sets
                    pipelineNode.bindDescriptorSets(&graph, &renderer, i, cmd);

                    // Dispatch the determined number of threads
                    cmd.dispatch(pipelineNode.compute_threads / 64, 1, 1);

                    for (uint32_t descriptorIdx : pipelineNode.descriptorSets) {
                        auto &descNode = graph.descriptorSetNodes[descriptorIdx];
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
                            }
                        }
                    }
				}
			}
			rpNode.postTransitions(&graph, &renderer, i);
			cmd.end();
		}
	}
}
}
