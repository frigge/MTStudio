#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace {
	struct {
		uint max_length;
	} settings;

    struct PtQueues
    {
	    uint32_t primaryIdx   = ~0u;
	    uint32_t extensionIdx = ~0u;
    } pt_queues;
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
	auto& settingsNode = graph.getBufferNode("settings");
	settingsNode.size = sizeof(settings);
	settingsNode.create(&graph, &renderer);
	BufferMapper mapper(settingsNode.buffers[0]);
	std::memcpy(mapper.data, &settings, sizeof(settings));
	settings.max_length = 3;
	pt_queues.primaryIdx   = graph.createRenderQueue("raytracing/rp");
	pt_queues.extensionIdx = graph.createRenderQueue("extension/post/rp");
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	auto& settingsNode = graph.getBufferNode("settings");
	BufferMapper mapper(settingsNode.buffers[0]);
	std::memcpy(mapper.data, &settings, sizeof(settings));
	
	ImGui::Begin("Properties");
	if (ImGui::CollapsingHeader("Settings")) {
		app.reset |= ImGui::InputInt("max_length", (int *)&settings.max_length);
	}
	ImGui::End();

	OneShotCommandBuffer cmd{renderer.ctx.dev,
	                         renderer.ctx.commandPool,
	                         renderer.ctx.graphicsQueue};

	RenderQueueElement &primary = graph.queues[pt_queues.primaryIdx];
	renderer.executeQueue(cmd.cmd, primary);

	RenderQueueElement &extension = graph.queues[pt_queues.extensionIdx];
	for (uint i = 0; i < settings.max_length; ++i) {
		renderer.executeQueue(cmd.cmd, extension);
	}
}
}
