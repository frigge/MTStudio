#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace {
struct {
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
	Texture normalMapTx;
	auto & normalMapNode = graph.getImageNode("microfacet/normalMap");
	normalMapTx.load("../resources/microfacet/BeckmanNormal_025x025_10000x10000.png", 4);
	normalMapNode.width = normalMapTx.width();
	normalMapNode.height = normalMapTx.height();
	normalMapNode.format = vk::Format(normalMapTx.format());
	normalMapNode.create(&graph, &renderer);
	auto & normalMapImage = graph.imageStore[normalMapNode.idx[0]];
	RenderGraph::uploadTexture(&renderer, normalMapTx, normalMapImage, true);11
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
}
}
