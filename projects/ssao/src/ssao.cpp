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

typedef struct SSAOSettings
{
	float   ssaoSize;
	int32_t numSamples;
} SSAOSettings;

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
	auto & ssaoSettingsNode = graph.getBufferNode("ssao/settings");
	ssaoSettingsNode.size = sizeof(SSAOSettings);
	ssaoSettingsNode.create(&graph, &renderer);
	{
		BufferMapper mapper(ssaoSettingsNode.buffers[0]);
		auto *       ssaoSettings = static_cast<SSAOSettings *>(mapper.data);
		ssaoSettings->numSamples  = 8;
		ssaoSettings->ssaoSize    = 0.1;
	}
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	ImGui::Begin("Properties");
	if (ImGui::CollapsingHeader("SSAO")) {
		BufferMapper mapper(graph.getBufferNode("ssao/settings").buffers[0]);
		auto *       ssaoSettings = static_cast<SSAOSettings *>(mapper.data);
		app.reset |=
		    ImGui::SliderFloat("SSAO Size", &ssaoSettings->ssaoSize, 0, 4);
		app.reset |=
		    ImGui::SliderInt("SSAO Samples", &ssaoSettings->numSamples, 4, 64);
	}
	ImGui::End();
}
}
