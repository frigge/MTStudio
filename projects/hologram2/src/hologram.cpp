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
	float dummy = 0;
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
	graph.getPipelineNode("hologram/speckle/pipe").compute_threads = w * h;
	graph.getPipelineNode("cx_to_radiance/pipe").compute_threads = w * h;
	graph.getPipelineNode("tonemapping/pipe").compute_threads = w * h;
	graph.getPipelineNode("hologram/compute_pdf/pipe").compute_threads = w * h;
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
	auto &gbufferRPNode = graph.getRenderPassNode("hologram/gbuffer/gbuffer");

	gbufferRPNode.inherit_swapchain_resolution = false;
	gbufferRPNode.width  = 256;
	gbufferRPNode.height = 256;

	glm::ivec2 count(4);
	for (auto node : cfg.nodes) {
		if (node.type_string == "MultiViewport") {
			for (auto &kv : node.settings) {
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
	}

	gbufferRPNode.width *= count.x;
	gbufferRPNode.height *= count.y;

	auto &settingsNode =
	    graph.getBufferNode("spectral_settings/waveoptic_settings");
	settingsNode.size += sizeof(settings);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	auto &settingsNode =
	    graph.getBufferNode("spectral_settings/waveoptic_settings");
	ImGui::Begin("Properties");
	if (ImGui::CollapsingHeader("Hologram")) {
		app.reset |= ImGui::DragInt("N Hologram Positions",
		                            &settings.n_hologram_points,
		                            1,
		                            0,
		                            MAX_HOLOGRAM_POINTS);
	}
	ImGui::End();

	{
		BufferMapper mapper(settingsNode.buffers[idx]);
		std::memcpy((char *)mapper.data + sizeof(SpectralSettings),
		            &settings,
		            sizeof(settings));
	}
}
}
