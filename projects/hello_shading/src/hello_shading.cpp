#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"
#include "image.h"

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
    Texture diffuseTx;
    diffuseTx.load("../resources/diffuse_tx.png", 4);
    auto & albedoTxNode = graph.getImageNode("diffuse_tx");
    albedoTxNode.width = diffuseTx.width();
    albedoTxNode.height = diffuseTx.height();
    albedoTxNode.create(&graph, &renderer);
    RenderGraph::uploadTexture(&renderer, diffuseTx, graph.imageStore[albedoTxNode.idx[0]], false);

    Texture specularTx;
    specularTx.load("../resources/specular_tx.png", 4);
    auto & specularTxNode = graph.getImageNode("specular_tx");
    specularTxNode.width = specularTx.width();
    specularTxNode.height = specularTx.height();
    specularTxNode.create(&graph, &renderer);
    RenderGraph::uploadTexture(&renderer, specularTx, graph.imageStore[specularTxNode.idx[0]], false);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
    static bool initialized = false;
    if(!initialized) {
        initialized = true;
        add_point_light(app, app.scenes.sub(0), graph, renderer, PointLight());
    }
}
}
