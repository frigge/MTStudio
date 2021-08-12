#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "fresnel_zones.h"

namespace
{
	ZoneSettings settings;
	ZoneInterface *interface_ = nullptr;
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
	auto &bufferNode = graph.getBufferNode("lut_parameters");
	bufferNode.size = sizeof(settings);

	//setup interface and computation graph
	auto &experiment = app.experiments.get("fresnel_zones");
	ZoneInterface interface;
	interface.lut_queue = graph.createRenderQueue("lookup_table/rp");
	experiment.settings.add(interface);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	if (!interface_) {
		interface_ = &cast<ZoneInterface>(
		    app.experiments.get("fresnel_zones").settings[0]);
	}

	if (ImGui::Begin("Properties")) {
		if (ImGui::CollapsingHeader("Fresnel Zones")) {
			interface_->lut_dirty |= ImGui::DragFloat("Min Depth",
			                                          &settings.min_depth,
			                                          .01f,
			                                          .0f,
			                                          settings.max_depth);
			interface_->lut_dirty |= ImGui::DragFloat("Max Depth",
			                                          &settings.max_depth,
			                                          .01f,
			                                          settings.min_depth,
			                                          100.f);
			interface_->lut_dirty |= ImGui::DragFloat(
			    "plate_size", &settings.plate_size, 0.01f, 0, 100.f);
			app.reset = interface_->lut_dirty;
		}
	}
	ImGui::End();

	{
		auto &       bufferNode = graph.getBufferNode("lut_parameters");
		BufferMapper mapper(bufferNode.buffers[0]);
		std::memcpy(mapper.data, &settings, sizeof(settings));
	}
	
	if (interface_->lut_dirty) {
		interface_->lut_dirty = false || app.commonGPUState.s < 2;
		OneShotCommandBuffer cmd(renderer.ctx.dev,
		                         renderer.ctx.commandPool,
		                         renderer.ctx.graphicsQueue);
		renderer.executeQueue(cmd.cmd, graph.queues[interface_->lut_queue]);
	}
}
}
