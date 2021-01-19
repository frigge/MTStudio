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

void init_hologram_pdf(App &               app,
                       RenderGraph::Graph &graph,
                       Renderer &          renderer)
{
	// init aperture cdf and tmp_cdf images
	auto &specleAccImageNode =
	    graph.getImageNode("hologram_recording/speckle_accumulation");
	auto &hologramPDFImageNode =
	    graph.getImageNode("hologram_recording/hologram_cdf_images/pdf");
	auto &hologramCDFTMPImageNode =
	    graph.getImageNode("hologram_recording/hologram_cdf_images/cdf_tmp");

	uint32_t w = specleAccImageNode.width;
	uint32_t h = specleAccImageNode.height;

	hologramPDFImageNode.width  = w;
	hologramPDFImageNode.height = h;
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
	init_hologram_pdf(app, graph, renderer);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
}
}
