#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct alignas(16) Aperture
{
	glm::mat4 trans{1};
	float     width{10.f};
	float     height{10.f};
	float     importance_sampling{1.f};
};

struct
{
	Aperture gpu_aperture_settings;
	bool symmetric_aperture{true};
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
			for (auto &kv : node.settings) {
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
	
	app.gui_callbacks.push_back(
	    {[&renderer, &graph, &app]() {
		     if (ImGui::CollapsingHeader("Aperture")) {
			     app.reset |= ImGui::Checkbox("symmetric_aperture",
			                                  &settings.symmetric_aperture);
			     app.reset |= ImGui::DragFloat(
			         settings.symmetric_aperture ? "aperture_size"
			                                     : "aperture_width",
			         &settings.gpu_aperture_settings.width,
			         0.01f,
			         0.0f,
			         100.f);
			     if (!settings.symmetric_aperture) {
				     app.reset |= ImGui::DragFloat(
				         "aperture_height",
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
			     app.reset |= ImGui::Checkbox("Importance Sampling",
			                                  &importance_sampling);
			     settings.gpu_aperture_settings.importance_sampling =
			         importance_sampling;
		     }
		     return false;
	     },
	     GuiCallbackType::PROPERTIES});
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
		auto &apertureSettingsNode = graph.getBufferNode("spectral_settings/aperture_settings");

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
