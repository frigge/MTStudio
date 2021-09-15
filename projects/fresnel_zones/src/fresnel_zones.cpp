#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "../../aperture/src/aperture.h"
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

	for (auto &node : cfg.nodes) {
		if (node.type_string != "FresnelSettings") continue;
		for (auto kv : node.settings.list) {
			kv.value_parser.str = kv.value;
			if (kv.key == "min_depth") {
				settings.min_depth = cfg::parse_float(kv.value);
			} else if (kv.key == "max_depth") {
				settings.max_depth = cfg::parse_float(kv.value);
			}
		}
	}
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

	interface_->dirty |=
	    cast<ApertureInterface>(app.experiments.get("aperture").settings[0])
	        .dirty;

	if (ImGui::Begin("Properties")) {
		if (ImGui::CollapsingHeader("Fresnel Zones")) {
			ImGui::Text("Dirty: %s", interface_->dirty ? "true" : "false");
			interface_->dirty |= ImGui::DragFloat("Min Depth",
			                                      &settings.min_depth,
			                                      .001f,
			                                      .0f,
			                                      settings.max_depth);
			interface_->dirty |= ImGui::DragFloat("Max Depth",
			                                      &settings.max_depth,
			                                      .001f,
			                                      settings.min_depth,
			                                      100.f);

			app.reset |= interface_->dirty;
		}
	}
	ImGui::End();

	{
		auto &       bufferNode = graph.getBufferNode("lut_parameters");
		BufferMapper mapper(bufferNode.buffers[0]);
		std::memcpy(mapper.data, &settings, sizeof(settings));
	}
	
	if (interface_->dirty) {
		interface_->dirty = false;
		OneShotCommandBuffer cmd(renderer.ctx.dev,
		                         renderer.ctx.commandPool,
		                         renderer.ctx.graphicsQueue);
		renderer.executeQueue(cmd.cmd, graph.queues[interface_->lut_queue]);
	}
}
}
