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
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	auto &exp = app.experiments[app.experimentMap["fourier_transform"]];
	auto &settings = cast<FFTSettings>(exp.settings[0]);
	BufferMapper mapper(renderer.ctx.dev,
	                    graph.getBufferNode("fft_copy_settings").buffers[idx]);
	std::memcpy(mapper.data, &settings, sizeof(settings));
}
}
