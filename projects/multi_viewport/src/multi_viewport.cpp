#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"
#include "list.h"

namespace
{
struct
{
    glm::ivec2 viewportSplit{4,4}; // currently no UI, so these values are always used.
	struct {
		glm::mat4 view;
		glm::mat4 proj;
	} viewports[256];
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

void init_gbuffer_rp(RenderGraph::Graph &graph, Renderer &renderer, const char* rpName, uint32_t i)
{
	uint32_t rpIdx = graph.renderPassNodeMap[rpName];
	auto& rpNode = graph.getRenderPassNode(rpName);
    auto &pass = renderer.passes[rpIdx];

	uint32_t numViewports = settings.viewportSplit.x * settings.viewportSplit.y;
    auto viewports = Array<vk::Viewport>();
    auto scissors  = Array<vk::Rect2D>();
	viewports.resize(numViewports);
    scissors.resize(numViewports);

    // Generate viewports
    glm::uvec2 viewportExtent{pass.width / settings.viewportSplit.x, pass.height / settings.viewportSplit.y};
    for (uint32_t viewportIdx = 0; viewportIdx < numViewports; ++viewportIdx) {
		glm::uvec2 viewportIdx2d{viewportIdx % settings.viewportSplit.x,
		                         viewportIdx / settings.viewportSplit.y};

		// set the viewport and the scissor
		scissors[viewportIdx] =
		    vk::Rect2D({int32_t(viewportIdx2d.x * viewportExtent.x),
		                int32_t(viewportIdx2d.y * viewportExtent.y)},
		               {viewportExtent.x, viewportExtent.y});

		viewports[viewportIdx] = vk::Viewport{float(viewportIdx2d.x * viewportExtent.x),
		                      float(viewportIdx2d.y * viewportExtent.y),
		                      float(viewportExtent.x),
		                      float(viewportExtent.y),
		                      0.0f,
		                      1.f};
	}

    {  // begin pNode.draw
        auto cmd = pass.beginSubCommandBuffer(i);
        rpNode.preTransitions(&graph, &renderer, i);
        for(uint32_t pipelineIdx : rpNode.pipelines) {
			auto &pipelineNode = graph.pipelineNodes[pipelineIdx];
			// Record once per viewport
            pipelineNode.bindDescriptorSets(&graph, &renderer, i, cmd);
            auto pipeline = pipelineNode.getPipeline(&renderer);
			auto& graphicsPipeline = renderer.graphicsPipelines[pipelineNode.idx];
            graphicsPipeline.viewports = viewports;
            graphicsPipeline.scissors = scissors;
            graphicsPipeline.viewportState.setPViewports(graphicsPipeline.viewports.begin());
            graphicsPipeline.viewportState.setPScissors(graphicsPipeline.scissors.begin());
            graphicsPipeline.viewportState.setViewportCount(numViewports);
            graphicsPipeline.viewportState.setScissorCount(numViewports);

			{  // begin pipeline.bind
				cmd.bindPipeline(pipeline->bindPoint, pipeline->pipeline);
				cmd.setViewport(0,  numViewports, viewports.begin());
				cmd.setScissor(0, numViewports, scissors.begin());
			}  // end pipeline.bind

			pipelineNode.executeGraphics(&graph, &renderer, i, cmd);

			for (uint32_t idx : pipelineNode.descriptorSets) {
                auto &descNode = graph.descriptorSetNodes[idx];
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
                        // bufferNode
                        //     .buffers[std::min(size_t(i), bufferNode.buffers.size() - 1)]
                        //     .memoryBarrier(cmd);
                    }
                }
            }
		}
        rpNode.postTransitions(&graph, &renderer, i);
        cmd.end();
    }// end pNode.draw
}

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
    if(graph.bufferNodeMap.contains("viewports")) {
        auto& viewportsBuffer = graph.getBufferNode("viewports");
		viewportsBuffer.size = sizeof(settings); // TODO capped at 16x16 atm
	}
    if(graph.renderPassNodeMap.contains("viewport_generation/rp")) {
        auto&generationPass = graph.getRenderPassNode("viewport_generation/rp");
        auto&generationPipe = graph.getPipelineNode("viewport_generation/pipe");
		generationPipe.compute_threads = 256; // TODO viewports capped at 16x16 atm
		//generationPass.customDraw = true;
    }
    if(graph.renderPassNodeMap.contains("gbuffer/gbuffer")) {
        auto&gbufferPass = graph.renderPassNodes[graph.renderPassNodeMap["gbuffer/gbuffer"]];
		gbufferPass.customDraw = true;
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
        for (uint32_t rpIdx = 0; rpIdx < graph.renderPassNodes.size(); ++rpIdx) {
            const auto &rpNode = graph.renderPassNodes[rpIdx];
            if (rpNode.name.endsWith("viewport_generation/rp")) {
                //init_generation_rp(graph, renderer, rpIdx);
            }
            if (rpNode.name.endsWith("gbuffer")) {
				for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
                    init_gbuffer_rp(graph, renderer, rpNode.name.begin(), i);
                }
            }
        }
    }
	{
		/*auto &scene = app.scenes.sub(app.active_scene);
		auto &cam = app.cameras[scene.camIdx];
		auto &camobj = scene.objects[cam.objIdx];
        auto &model  = scene.transformations[camobj.transformationIdx];

        glm::mat4 view = glm::inverse(model);
        glm::mat4 proj = glm::perspective(
            glm::radians(cam.fov), cam.res.x / float(cam.res.y), cam.near, cam.far);
        proj[1][1] *= -1.f;
		for(int i = 0; i < settings.viewportSplit.x * settings.viewportSplit.y; ++i) {
			settings.viewports[i] = {view, proj};
		}*/
		auto &       settingsBufferNode = graph.getBufferNode("viewports");
		BufferMapper settingsMapper(settingsBufferNode.buffers[0]);
		std::memcpy(settingsMapper.data, &settings, sizeof(settings));
	}
}
}
