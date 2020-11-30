#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace {
	struct GaborSettings
	{
	    uint32_t kernel_size          = 4;
	    uint32_t max_steps            = 1;
	    float    coherence_scale      = 1.f;
	    float    propagation_distance = 0.f;
	    float    receiver_scale       = 1.f;
	    float    jitter_radius        = 1.f;
    } settings;
    }  // namespace

void init_gabor_kernel_test(App &               app,
                            GLFWwindow *        window,
                            RenderGraph::Graph &graph,
                            Renderer &          renderer,
                            const SceneConfig & cfg)
{
	auto &gaborSettingsNode = graph.getBufferNode("cx_convolution/kernel_settings");

	gaborSettingsNode.size = sizeof(settings);
	auto &scene = app.scenes[app.active_scene];
	// uint32_t lightIdx = scene.objects.size();
	// add_point_light(scene,
	//                 graph,
	//                 renderer,
	//                 PointLight{glm::vec4(0.f, 0.f, 0.f, 1.f), glm::vec4(1)});
	// scene.commonGPUState.current_selection = lightIdx;

	app.gui_callbacks.push_back(
	    {[&renderer, &graph, &app]() {
			 if (ImGui::CollapsingHeader("kernel settings")) {
				 app.reset |= ImGui::DragInt("Kernel Size", (int*)&settings.kernel_size, 1, 1, 32);
				 app.reset |= ImGui::DragFloat("Coherence Scale", &settings.coherence_scale, 0.01, 0.01f, 100.f);
				 app.reset |= ImGui::DragInt("Max Steps Size", (int*)&settings.max_steps, 1, 1, 32);
				 app.reset |= ImGui::DragFloat("Propagation Distance", &settings.propagation_distance, 0.01f, 0.f, 1000.f);
				 app.reset |= ImGui::DragFloat("Receiver Scale", &settings.receiver_scale, 0.01f, 0.f, 1000.f);
				 app.reset |= ImGui::DragFloat("Jitter Radius", &settings.jitter_radius, 0.01f, 0.f, 2.f);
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
	auto s = app.scenes[app.active_scene].commonGPUState.s;
	bool enabled_changed = RenderGraph::enable_renderpass(graph, renderer, "init/rp", s == 0);
	enabled_changed |= RenderGraph::enable_renderpass(
	    graph, renderer, "update/rp", s > 0 && s < settings.max_steps);

	enabled_changed |= RenderGraph::enable_renderpass(
	    graph, renderer, "cx_convolution/kernel/rp", s < settings.max_steps);

	if (enabled_changed) {
		renderer.ctx.dev.waitIdle();
		// TODO too lazy to find the renderpasses i actually need to re
		// record, so just re record everything. For each image that is
		// used in this renderpass the set of transitions in the previous
		// and next renderpass have potentially changed
		for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
			for (auto &node : graph.renderPassNodes) {
				node.fillCommandBuffer(&graph, &renderer, i);
			}
		}
	}
	{
		auto &       settingsNode = graph.getBufferNode("cx_convolution/kernel_settings");
		BufferMapper mapper(settingsNode.buffers[idx]);
		std::memcpy(mapper.data, &settings, sizeof(settings));
	}
}
}
