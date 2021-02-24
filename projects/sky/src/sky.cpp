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

void init_sky(RenderGraph::Graph &graph,
              Renderer &          renderer,
              const SceneConfig & cfg)
{
	const char *skyFileName = nullptr;
	for (const auto &node : cfg.nodes) {
		if (node.type == 1) {
			for (const auto &kv : node.settings) {
				if (kv.key == "sky") {
					skyFileName = kv.value.begin();
				}
			}
		}
	}

	if (skyFileName) {
		Texture skytx;
		skytx.load(skyFileName, 4);
		auto &skyImageNode  = graph.getImageNode("sky");
		skyImageNode.width  = skytx.width();
		skyImageNode.height = skytx.height();

		auto &skypdfPipelineNode  = graph.getPipelineNode("sky_pdf/pipe");
		auto &skycdfuPipelineNode = graph.getPipelineNode("sky_cdf/cdf_u/pipe");
		auto &skycdfvPipelineNode = graph.getPipelineNode("sky_cdf/cdf_v/pipe");
		skypdfPipelineNode.compute_threads  = skytx.width() * skytx.height();
		skycdfuPipelineNode.compute_threads = skytx.width() * skytx.height();
		skycdfvPipelineNode.compute_threads = skytx.width() * skytx.height();
		auto &skypdfImageNode  = graph.getImageNode("sky_cdf_images/pdf");
		auto &skycdfNode       = graph.getImageNode("sky_cdf_images/cdf");
		auto &skytmpCDFNode    = graph.getImageNode("sky_cdf_images/cdf_tmp");
		skypdfImageNode.width  = skytx.width();
		skypdfImageNode.height = skytx.height();
		skycdfNode.width       = skytx.width();
		skycdfNode.height      = skytx.height() + 1;
		skytmpCDFNode.width    = skytx.width();
		skytmpCDFNode.height   = skytx.height() + 1;

		skyImageNode.create(&graph, &renderer);
		RenderGraph::uploadTexture(
		    &renderer, skytx, graph.imageStore[skyImageNode.idx[0]]);
	}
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
	init_sky(graph, renderer, cfg);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
}
}
