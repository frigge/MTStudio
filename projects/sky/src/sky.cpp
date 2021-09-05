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
	const char *skyFileName      = nullptr;
	const char *skyImageNodeName = "sky/sky";
	bool        compute_sky_pdf  = false;
	for (const auto &node : cfg.nodes) {
		if (node.type_string != "Sky") continue;
		for (const auto &kv : node.settings.list) {
			if (kv.key == "path") { skyFileName = kv.value.begin(); }
			else if (kv.key == "pdf") {
				compute_sky_pdf = cfg::parse_bool(kv.value);
			}
			else if (kv.key == "skyimagenode") {
				skyImageNodeName = kv.value.begin();
			}
		}
	}

	if (!skyFileName) { return; }
	Texture skytx;
	skytx.load(skyFileName, 4);

	auto &skyImageNode  = graph.getImageNode(skyImageNodeName);
	skyImageNode.width  = skytx.width();
	skyImageNode.height = skytx.height();

	if (compute_sky_pdf) {
		auto &skypdfPipelineNode = graph.getPipelineNode("sky_pdf/pipe");
		skypdfPipelineNode.compute_threads = skytx.width() * skytx.height();
		auto &skypdfImageNode  = graph.getImageNode("sky_images/pdf");
		skypdfImageNode.width  = skytx.width();
		skypdfImageNode.height = skytx.height();
	}

	skyImageNode.create(&graph, &renderer);
	RenderGraph::uploadTexture(
	    &renderer, skytx, graph.imageStore[skyImageNode.idx[0]], true);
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
