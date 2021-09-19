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
    Texture specularTx;
	auto &  diffuseImageNode  = graph.getImageNode("diffuse_tx");
	auto &  specularImageNode = graph.getImageNode("specular_tx");
	// EXERCISE_TODO load the diffuse and specular textures into the
	// provided Texture objects using the "load" method.  assume that
	// the textures have 4 channels. Then pass the correct width,
	// height and format from the textures on the image nodes. 

	// delete this ==>
	diffuseTx.load("../resources/diffuse_tx.png", 4);
    specularTx.load("../resources/specular_tx.png", 4);
	diffuseImageNode.width   = diffuseTx.width();
	diffuseImageNode.height  = diffuseTx.height();
	diffuseImageNode.format  = vk::Format(diffuseTx.format());
	specularImageNode.width  = specularTx.width();
	specularImageNode.height = specularTx.height();
	specularImageNode.format = vk::Format(specularTx.format());
	// <==

	// this creates the images by adding them to the graph.imageStore array.
    diffuseImageNode.create(&graph, &renderer);
    specularImageNode.create(&graph, &renderer);

	auto &diffuseImage  = graph.imageStore[diffuseImageNode.idx[0]];
	auto &specularImage = graph.imageStore[specularImageNode.idx[0]];

	// EXERCISE_TODO upload the textures into the images on the GPU
	// using the correct API function provided by vkrenderer (see the
	// corresponding theoretical exercise).

	// delete this ==>
	RenderGraph::uploadTexture(&renderer, diffuseTx, diffuseImage, true);
    RenderGraph::uploadTexture(&renderer, specularTx, specularImage, true);
	// <==
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
}
}
