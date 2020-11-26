#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace {
	struct GaborSettings
	{
		int kernel_size{4};
	} gabor_settings;
}

void init_gabor_kernel_test(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)
{
	auto &gaborSettingsNode = graph.getBufferNode("kernel_settings");
	gaborSettingsNode.size = sizeof(gabor_settings);

	app.gui_callbacks.push_back(
	    {[&renderer, &graph, &app]() {
			 if (ImGui::CollapsingHeader("kernel settings")) {
				 app.reset |= ImGui::DragInt("Kernel Size", (int*)&gabor_settings.kernel_size, 1, 1, 32);
			 }
			 return true;
		 }, GuiCallbackType::PROPERTIES});
}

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
	init_gabor_kernel_test(app, window, graph, renderer, cfg);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	//todo do filtering iteratively, similar to angular spectrum
	{
		auto &       settingsNode = graph.getBufferNode("kernel_settings");
		BufferMapper mapper(renderer.ctx.dev, settingsNode.buffers[idx]);
		std::memcpy(mapper.data, &gabor_settings, sizeof(gabor_settings));
	}
	
}
}
