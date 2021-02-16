#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"
#include "list.h"

namespace
{
struct
{
    glm::ivec2 viewportSplit{4,4};
	glm::ivec2 viewportSize{1024,1024};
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

void init_gbuffer_rp(RenderGraph::Graph &graph, Renderer &renderer, const char* rpName)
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
    for(uint32_t pipelineIdx : rpNode.pipelines) {
		auto &pipelineNode = graph.pipelineNodes[pipelineIdx];
	    if(pipelineNode.type == RenderGraph::PipelineType::Graphics) {
            auto& graphicsPipeline = renderer.graphicsPipelines[pipelineNode.idx];
			graphicsPipeline.scissors = scissors;
			graphicsPipeline.viewports = viewports;
		}
	}
}

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{

    for (auto node : cfg.nodes) {
        if (node.type_string == "MultiViewport") {
            for (auto &kv : node.settings) {
                kv.value_parser.str = kv.value;
                if (kv.key == "viewports") {
                    settings.viewportSplit = glm::ivec2(glm::ceil(glm::sqrt(cfg::parse_float(parse_next_token(kv.value_parser).str))));
                }
                if (kv.key == "viewport_resolution") {
                    settings.viewportSize = glm::ivec2(cfg::parse_int(parse_next_token(kv.value_parser).str));
                }
            }
        }
    }

    auto &viewportsBuffer = graph.getBufferNode("viewports");
    viewportsBuffer.size = sizeof(settings); // TODO capped at 16x16 atm
	viewportsBuffer.per_swapchain_image = true;

    auto &generationPipe = graph.getPipelineNode("viewport_generation/pipe");
    generationPipe.compute_threads = 256; // TODO viewports capped at 16x16 atm

    auto& gbufferPass = graph.renderPassNodes[graph.renderPassNodeMap["gbuffer/gbuffer"]];
    gbufferPass.inherit_swapchain_resolution = false;
    gbufferPass.width = settings.viewportSplit.x * settings.viewportSize.x;
    gbufferPass.height = settings.viewportSplit.y * settings.viewportSize.y;
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
    static bool initialized = false;
    ImGui::Begin("Properties");
    if (ImGui::CollapsingHeader("Multi Viewport")) {
        if(ImGui::InputInt2("Split", reinterpret_cast<int*>(&settings.viewportSplit))) {
            auto& gbufferPass = graph.renderPassNodes[graph.renderPassNodeMap["gbuffer/gbuffer"]];
			for(int dim = 0; dim < glm::ivec2::length(); ++dim) {
				settings.viewportSplit[dim] =
				    glm::clamp(settings.viewportSplit[dim], 1, 4);
				settings.viewportSize[dim] =
				    (dim == 0 ? gbufferPass.width : gbufferPass.height) /
				    settings.viewportSplit[dim];
			}
            initialized = false;
        }
    }
    ImGui::End();

	if (!initialized) {
		initialized = true;
		for (uint32_t rpIdx = 0; rpIdx < graph.renderPassNodes.size();
		     ++rpIdx) {
			auto &rpNode = graph.renderPassNodes[rpIdx];
			if (rpNode.name.endsWith("gbuffer")) {
                init_gbuffer_rp(graph, renderer, rpNode.name.begin());
				renderer.waitForLastFrame();
				for(int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
					rpNode.fillCommandBuffer(&graph, &renderer, i);
				}
			}
		}
	}
    {
		auto &       settingsBufferNode = graph.getBufferNode("viewports");
		BufferMapper settingsMapper(settingsBufferNode.buffers[idx]);
		std::memcpy(settingsMapper.data, &settings, sizeof(glm::ivec2) * 2);
	}
}

}
