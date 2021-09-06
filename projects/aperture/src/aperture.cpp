#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "aperture.h"

namespace
{
ApertureSettings   settings;
ApertureInterface *interface_{nullptr};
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
	auto &exp  = app.experiments.get("aperture");
	exp.settings.add(ApertureInterface{});

	auto &apertureSettingsNode =
	    graph.getBufferNode("aperture_settings");
	apertureSettingsNode.size += sizeof(Aperture);

	settings.gpu_aperture_settings.trans[3] = glm::vec4(0, 0, 0.4, 1);
	if (app.scenes.list.size() > app.active_scene) {
		add_object(app.scenes.sub(app.active_scene),
		           "Aperture",
		           SceneObjectType::OBJECT,
		           ~0u,
		           settings.gpu_aperture_settings.trans);
	}


	for (auto node : cfg.nodes) {
		if (node.type_string == "Aperture") {
			for (auto &kv : node.settings.list) {
				kv.value_parser.str = kv.value;
				if (kv.key == "size") {
					cfg::assert_token_type(
					    kv.value_parser,
					    cfg::peek_next_token(kv.value_parser),
					    cfg::Token::Type::Number);
					settings.gpu_aperture_settings.width =
					    cfg::parse_int(parse_next_token(kv.value_parser).str);
					if (cfg::peek_next_token(kv.value_parser).type !=
					    cfg::Token::Type::Number) {
						settings.gpu_aperture_settings.height =
						    settings.gpu_aperture_settings.width;
					} else {
						settings.gpu_aperture_settings.height = cfg::parse_int(
						    parse_next_token(kv.value_parser).str);
					}
				} else if (kv.key == "importance_sampling") {
					cfg::assert_token_type(
					    kv.value_parser,
					    cfg::peek_next_token(kv.value_parser),
					    cfg::Token::Type::Name);
					settings.gpu_aperture_settings.importance_sampling =
					    cfg::parse_bool(parse_next_token(kv.value_parser).str);
				}
			} } }
	
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	if (!interface_) {
		interface_ = &cast<ApertureInterface>(
		    app.experiments.get("aperture").settings[0]);
	}

	interface_->dirty = false;
	ImGui::Begin("Properties");
	if (ImGui::CollapsingHeader("Aperture")) {
		ImGui::Text("Dirty: %s", interface_->dirty ? "true" : "false");
		interface_->dirty |=
		    ImGui::Checkbox("symmetric_aperture", &settings.symmetric_aperture);
		interface_->dirty |= ImGui::DragFloat(
		    settings.symmetric_aperture ? "aperture_size" : "aperture_width",
		    &settings.gpu_aperture_settings.width,
		    0.01f,
		    0.0f,
		    100.f);
		if (!settings.symmetric_aperture) {
			interface_->dirty |=
			    ImGui::DragFloat("aperture_height",
			                     &settings.gpu_aperture_settings.height,
			                     0.01f,
			                     0.0f,
			                     100.f);
		} else {
			settings.gpu_aperture_settings.height =
			    settings.gpu_aperture_settings.width;
		}
		bool importance_sampling =
		    settings.gpu_aperture_settings.importance_sampling;
		app.reset |=
		    ImGui::Checkbox("Importance Sampling", &importance_sampling);
		settings.gpu_aperture_settings.importance_sampling =
		    importance_sampling;
		app.reset |= interface_->dirty;
	}
	ImGui::End();

	auto &apertureSettingsNode =
	    graph.getBufferNode("aperture_settings");

	if (app.scenes.list.size() > app.active_scene) {
		auto &scene = app.scenes.sub(app.active_scene);
		if (scene.objectMap.contains("Aperture")) {
			auto &obj   = scene.objects[scene.objectMap["Aperture"]];
			auto  trans = scene.transformations[obj.transformationIdx];
			settings.gpu_aperture_settings.trans = trans;
		}
			
	    }

	    BufferMapper mapper(apertureSettingsNode.buffers[0]);
		std::memcpy(
		    mapper.data, &settings.gpu_aperture_settings, sizeof(Aperture));
}
}
