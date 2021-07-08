#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct
{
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
	auto & settings = graph.getBufferNode("raymarching_settings");
	settings.size = sizeof(settings);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	ImGui::Begin("Properties");
	if (ImGui::CollapsingHeader("Screenspace Raymarching")) {
		ImGui::PushID("SSR_Samples");
		if (ImGui::SliderInt("Samples", &settings.numSamples, 4, 64)) {
			BufferMapper mapper(
			    graph.getBufferNode("raymarching_settings").buffers[0]);
			memcpy(mapper.data, &settings, sizeof(settings));
		}
		ImGui::PopID();
	}
	ImGui::End();
}
}
