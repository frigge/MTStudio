#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct
{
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
	for (const auto &node : cfg.nodes) {
		if (node.type_string == "Hologram") {
			for (auto kv : node.settings) {
				kv.value_parser.str = kv.value;
				if (kv.key == "image") {
					Texture tx;
					tx.load(kv.value, 1);

					auto &apertureImageNode =
					    graph.getImageNode("aperture/aperture");
					apertureImageNode.width  = tx.width();
					apertureImageNode.height = tx.height();
					apertureImageNode.create(&graph, &renderer);
					RenderGraph::uploadTexture(
					    &renderer,
					    tx,
					    graph.imageStore[apertureImageNode.idx[0]]);
				}
			}
		}
	}

    auto &ain = graph.getImageNode("aperture/aperture");
	graph.getPipelineNode("hologram_reconstruction/pipe").compute_threads =
	    ain.width * ain.height * ain.depth + 64;
    
    auto &r = graph.getImageNode("reconstruction");
	graph.getPipelineNode("cx_to_radiance/pipe").compute_threads =
	    r.width * r.height * r.depth + 64;
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
}
}
