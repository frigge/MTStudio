#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace {
	struct PerlinSettings
	{
		glm::ivec2 n{4};
	} perlin_settings;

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
	auto &perlinSettingsNode = graph.getBufferNode("perlin_settings");
	perlinSettingsNode.size = sizeof(perlin_settings);

	auto &gaborSettingsNode = graph.getBufferNode("gabor_settings");
	gaborSettingsNode.size = sizeof(gabor_settings);

	app.gui_callbacks.push_back(
	    {[&renderer, &graph, &app]() {
			 if (ImGui::CollapsingHeader("noise settings")) {
				 app.reset |= ImGui::DragInt2("perlin repeat", (int*)&perlin_settings.n, 1);
				 app.reset |= ImGui::DragInt("Kernel Size", (int*)&gabor_settings.kernel_size, 1);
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
	{
		auto &       settingsNode = graph.getBufferNode("perlin_settings");
		BufferMapper mapper(renderer.ctx.dev, settingsNode.buffers[idx]);
		std::memcpy(mapper.data, &perlin_settings, sizeof(perlin_settings));
	}
	{
		auto &       settingsNode = graph.getBufferNode("gabor_settings");
		BufferMapper mapper(renderer.ctx.dev, settingsNode.buffers[idx]);
		std::memcpy(mapper.data, &gabor_settings, sizeof(gabor_settings));
	}
}
}
