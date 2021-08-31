#include "glm_include.h"
#include "rendergraph.h"

#include "../../spectral/src/wave_optics.h"
#include "scene_config.h"
#include "scene_config_parser.h"

#define MAX_HOLOGRAM_POINTS 1024

namespace
{
struct
{
	int n_hologram_points = 0;
	float gbuffer_area = 0;
	glm::vec2 holo_offset = glm::vec2(0, 0);
} settings;
struct
{
	float left{-1.f};
	float right{1.f};
	float top{1.f};
	float bottom{-1.f};
} ortho_camera;
}  // namespace

void init_hologram(App &               app,
                       RenderGraph::Graph &graph,
                       Renderer &          renderer)
{
	// the rest needs to have resolution of aperture
	auto &specleAccImageNode = graph.getImageNode("speckle_accumulation");
	uint32_t w = specleAccImageNode.width;
	uint32_t h = specleAccImageNode.height;


	// set correct number of threads for the whole hologram
	graph.getPipelineNode("hologram/speckle/pipe").compute_threads = w * h + 64;
	graph.getPipelineNode("hologram_reference_wave_scaling/pipe").compute_threads = w * h + 64;
	graph.getPipelineNode("cx_to_radiance/pipe").compute_threads = w * h + 64;
	graph.getPipelineNode("cx_to_phase_amplitude/pipe").compute_threads = w * h + 64;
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
	init_hologram(app, graph, renderer);
	// TODO: change this, just a test
	auto &gbufferRPNode = graph.getRenderPassNode("hologram/gbuffer/gbuffer");

	gbufferRPNode.inherit_swapchain_resolution = false;
	gbufferRPNode.width  = 256;
	gbufferRPNode.height = 256;

	glm::ivec2 count(4);
	for (auto node : cfg.nodes) {
		if (node.type_string == "MultiViewport") {
			for (auto &kv : node.settings.list) {
				kv.value_parser.str = kv.value;

				if (kv.key == "viewport_resolution") {
					cfg::assert_token_type(
					    kv.value_parser,
					    cfg::peek_next_token(kv.value_parser),
					    cfg::Token::Type::Number);
					gbufferRPNode.width =
					    cfg::parse_int(parse_next_token(kv.value_parser).str);

					if (cfg::peek_next_token(kv.value_parser).type !=
					    cfg::Token::Type::Number)
						gbufferRPNode.height = gbufferRPNode.width;
					else
						gbufferRPNode.height = cfg::parse_int(
						    parse_next_token(kv.value_parser).str);
				} else if (kv.key == "num_viewports") {
					cfg::assert_token_type(
					    kv.value_parser,
					    cfg::peek_next_token(kv.value_parser),
					    cfg::Token::Type::Number);
					count.x =
					    cfg::parse_int(parse_next_token(kv.value_parser).str);

					if (cfg::peek_next_token(kv.value_parser).type !=
					    cfg::Token::Type::Number)
						count.y = count.x;
					else
						count.y = cfg::parse_int(
						    parse_next_token(kv.value_parser).str);
				}
			}
		}
		else if (node.type_string == "OrthoCamera")
		{
			for (auto &kv : node.settings.list){
				kv.value_parser.str = kv.value;

				if(kv.key == "left"){
					cfg::assert_token_type(
						kv.value_parser,
						cfg::peek_next_token(kv.value_parser),
						cfg::Token::Type::Number);
					ortho_camera.left = cfg::parse_float(parse_next_token(kv.value_parser).str);
				}
				else if(kv.key == "right"){
					cfg::assert_token_type(
						kv.value_parser,
						cfg::peek_next_token(kv.value_parser),
						cfg::Token::Type::Number);
					ortho_camera.right = cfg::parse_float(parse_next_token(kv.value_parser).str);
				}
				else if(kv.key == "bottom"){
					cfg::assert_token_type(
						kv.value_parser,
						cfg::peek_next_token(kv.value_parser),
						cfg::Token::Type::Number);
					ortho_camera.bottom = cfg::parse_float(parse_next_token(kv.value_parser).str);
				}
				else if(kv.key == "top"){
					cfg::assert_token_type(
						kv.value_parser,
						cfg::peek_next_token(kv.value_parser),
						cfg::Token::Type::Number);
					ortho_camera.top = cfg::parse_float(parse_next_token(kv.value_parser).str);
				}
				else if(kv.key == "holo_offset_x"){
					cfg::assert_token_type(
						kv.value_parser,
						cfg::peek_next_token(kv.value_parser),
						cfg::Token::Type::Number);
					settings.holo_offset.x = cfg::parse_float(parse_next_token(kv.value_parser).str);
				}
				else if(kv.key == "holo_offset_y"){
					cfg::assert_token_type(
						kv.value_parser,
						cfg::peek_next_token(kv.value_parser),
						cfg::Token::Type::Number);
					settings.holo_offset.y = cfg::parse_float(parse_next_token(kv.value_parser).str);
				}
			}
		}
	}

	gbufferRPNode.width *= count.x;
	gbufferRPNode.height *= count.y;

	auto &settingsNode = graph.getBufferNode("spectral_settings/waveoptic_settings"); 
	settingsNode.size += sizeof(settings);

	// auto &cam   = app.cameras[scene.camIdx];
	// cam.res     = glm::ivec2(apertureImageNode.width,
	// apertureImageNode.height); auto &obj = scene.objects[cam.objIdx];
	// scene.transformations[obj.transformationIdx] =
	// glm::inverse(glm::lookAt(glm::vec3(0, 0.0, -3.0f), glm::vec3(0), glm::vec3(0, 1, 0)));
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	auto &settingsNode = graph.getBufferNode("spectral_settings/waveoptic_settings");
	ImGui::Begin("Properties");
	if (ImGui::CollapsingHeader("Hologram")) {
		app.reset |= ImGui::DragInt("N Hologram Positions",
		                            &settings.n_hologram_points,
		                            1,
		                            0,
		                            MAX_HOLOGRAM_POINTS);
									
		app.reset |= ImGui::DragFloat2("Holo Offset", glm::value_ptr(settings.holo_offset), 0.001f, -5.0f, 5.0f);
	}
	if(ImGui::CollapsingHeader("OrthoCamera")){
		app.reset |= ImGui::DragFloat("left",   &ortho_camera.left,   0.01f, -1.0f, 0.0f);
		app.reset |= ImGui::DragFloat("right",  &ortho_camera.right,  0.01f,  0.0f, 1.0f);
		app.reset |= ImGui::DragFloat("bottom", &ortho_camera.bottom, 0.01f, -1.0f, 0.0f);
		app.reset |= ImGui::DragFloat("top",    &ortho_camera.top,    0.01f,  0.0f, 1.0f);
	}
	ImGui::End();

	{
		settings.gbuffer_area = (ortho_camera.right - ortho_camera.left) * (ortho_camera.top - ortho_camera.bottom);
		BufferMapper mapper(settingsNode.buffers[idx]);
		std::memcpy((char*)mapper.data + sizeof(SpectralSettings), &settings, sizeof(settings));
	}

	// enable normalization render pass only all 100 steps
	// RenderGraph::enable_renderpass(graph, renderer, "normalize_radiance/normalize/rp", app.commonGPUState.s % 100 == 0);

	// overwrite projection matrix
	if(app.scenes.list.empty()) return;
	auto &scene = app.scenes.sub(app.active_scene);
	auto str = String().format("%s/vp", scene.modulePath.begin());

	if(graph.bufferNodeMap.contains(str))
	{
		auto &cam = app.cameras[scene.camIdx];
		glm::mat4 proj = glm::ortho(ortho_camera.left, 
									ortho_camera.right, 
									ortho_camera.bottom, 
									ortho_camera.top,
									cam.near,
									cam.far);
		proj[1][1] *= -1.0f;
		// glm::mat4 proj = glm::perspective(glm::radians(cam.fov),
		//                                   cam.res.x / float(cam.res.y),
		//                                   cam.near,
		//                                   cam.far);

		// proj[1][1] *= -1.f;

		auto& bufferNode = graph.getBufferNode(str.begin());
		auto device = renderer.ctx.dev;
		BufferMapper mapper(bufferNode.buffers[idx]);
		std::memcpy((uint8_t*)mapper.data + sizeof(glm::mat4), &proj, sizeof(glm::mat4));
	}
}
}
