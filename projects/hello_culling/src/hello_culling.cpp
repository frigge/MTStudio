#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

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

    RenderGraph::PipelineNode &fwdPipelineNode  = graph.getPipelineNode("forward_pipeline");
    RenderGraph::AssetNode    &assetNode        = graph.assetNodes[fwdPipelineNode.assets[0]];
    Array<BBox>               &boundingBoxes    = assetNode.objects.meshData.perMesh.boundingBoxes;

    RenderGraph::BufferNode &boundingBoxBufferNode = graph.getBufferNode("bounding_boxes");
    boundingBoxBufferNode.size = sizeof(uint32_t) + boundingBoxes.size() * 6 * sizeof(float);
    boundingBoxBufferNode.create(&graph, &renderer);
    {
        BufferMapper mapped(boundingBoxBufferNode.buffers[0]);
        *((uint32_t*)mapped.data) = boundingBoxes.size();
        std::memcpy(((char*)mapped.data) + sizeof(uint32_t), boundingBoxes.begin(), boundingBoxes.size() * 6 * sizeof(float));
    }

    RenderGraph::PipelineNode &cullPipelineNode = graph.getPipelineNode("culling_pipeline");
    cullPipelineNode.compute_threads = (64 + boundingBoxes.size());
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
    Scene &        activeScene = app.scenes.list[app.active_scene];
    Array<Camera> &cameras     = app.cameras;

    glm::mat4 view(1);
    glm::mat4 proj(1);

    auto &cam = app.cameras.last();
    auto &camobj = activeScene.objects[cam.objIdx];
    auto &model  = activeScene.transformations[camobj.transformationIdx];

    view = glm::inverse(model);
    proj = glm::perspective(glm::radians(cam.fov),
                            cam.res.x / float(cam.res.y),
                            cam.near,
                            cam.far);
    {
        BufferMapper mapper(
                graph.getBufferNode("ndc_camera").buffers[idx]);
        std::memcpy(mapper.data, &view, sizeof(glm::mat4));
        std::memcpy((uint8_t *)mapper.data + sizeof(glm::mat4),
                    &proj,
                    sizeof(glm::mat4));
    }
}
}
