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

void init_operation_rp(uint32_t rpIdx,
                       App &               app,
                       RenderGraph::Graph &graph,
                       Renderer &          renderer,
                       uint32_t            operation) {
    auto &rpNode = graph.renderPassNodes[rpIdx];
    rpNode.customDraw = true;

    const auto &pNode = graph.pipelineNodes[rpNode.pipelines[0]];
    const auto &descNode = graph.descriptorSetNodes[pNode.descriptorSets[0]];
    const auto &imgNode =
        graph.imageNodes[descNode.imageViewMeta[descNode.descriptors[0].idx]
            .imageIdx];

    auto &pass = renderer.passes[rpIdx];
    for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
        auto &img = graph.imageStore[imgNode.idx[i]];
        auto barrier      = Image::getMemoryBarrier(img.image, img.levels);
        auto cmd = pass.beginSubCommandBuffer(i);
        auto &pipeline     = renderer.computePipelines[pNode.idx];

        for(int lvl = 1; lvl <= imgNode.levels; ++lvl) {
            Image::memoryBarrier(cmd,
                                 barrier,
                                 vk::PipelineStageFlagBits::eTransfer,
                                 vk::PipelineStageFlagBits::eTransfer);
            cmd.pushConstants(pipeline.pipelineLayout.get(),
                              vk::ShaderStageFlagBits::eAllGraphics,
                              0,
                              sizeof(uint32_t),
                              &lvl);
            cmd.pushConstants(pipeline.pipelineLayout.get(),
                              vk::ShaderStageFlagBits::eAllGraphics,
                              sizeof(uint32_t),
                              sizeof(uint32_t),
                              &operation);
		}
        cmd.end();
    }
}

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
	if(!initialized) {
        for(int i = 0; i < graph.renderPassNodes.size(); ++i) {
            auto const& rpNode = graph.renderPassNodes[i];
            if(rpNode.name.endsWith("uniform_tex_operation/rp")) {
                init_operation_rp(i, app, graph, renderer, 0);
            }
        }
	}
}
}
