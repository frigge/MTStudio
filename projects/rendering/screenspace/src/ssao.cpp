#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct 
{
	float   size{0.1};
	int32_t numSamples{1};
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
	auto & settingsNode = graph.getBufferNode("ssao/settings");
	settingsNode.size = sizeof(settings);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	ImGui::Begin("Properties");
	if (ImGui::CollapsingHeader("SSAO")) {
		bool changed = false;
		changed |=
		    ImGui::SliderFloat("SSAO Size", &settings.size, 0, 4);
		changed |=
		    ImGui::SliderInt("SSAO Samples", &settings.numSamples, 4, 64);

		if (changed) {
			app.reset = true;
			BufferMapper mapper(
			    graph.getBufferNode("ssao/settings").buffers[0]);
			memcpy(mapper.data, &settings, sizeof(settings));
		}
	}
	ImGui::End();
}
}
