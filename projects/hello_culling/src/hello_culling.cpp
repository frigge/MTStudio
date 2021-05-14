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

    // The object_loading project computes a set of object-space bounding boxes for us, one for each mesh/object in our asset.
    Array<BBox>               &boundingBoxes    = assetNode.objects.meshData.perMesh.boundingBoxes;

    // Since we want to use the bounding boxes in our GPU culling algorithm, we need to write them to a buffer.
    RenderGraph::BufferNode &boundingBoxBufferNode = graph.getBufferNode("bounding_boxes");
    boundingBoxBufferNode.size = sizeof(uint32_t) + boundingBoxes.size() * sizeof(BBox);
    boundingBoxBufferNode.create(&graph, &renderer);

    {
        BufferMapper mapped(boundingBoxBufferNode.buffers[0]);
        // The first 4 bytes of our buffer represent the number of objects in the scene.
        *((uint32_t*)mapped.data) = boundingBoxes.size();

        // The remaining space is used filled entirely with the bounding box data itself:
        // We have 3 floats for min and 3 floats for max for each - 6 floats per object total.
        std::memcpy(((char *) mapped.data) + sizeof(uint32_t), boundingBoxes.begin(),
                    boundingBoxes.size() * 6 * sizeof(float));
    }

    RenderGraph::PipelineNode &cullPipelineNode = graph.getPipelineNode("culling/pipe");

    // Compute shaders define highly parallelized operations to be executed on the GPU.
    // Workgroups of a specific size perform the same task simultaneously, each for a small subset of the input.
    // The size of these workgroups (also called local size) is defined in the compute shader!
    // EXERCISE_TODO: Configure the number of compute_threads in the given PipelineNode!
    //                We want to have one worker thread per object, but we can only dispatch entire workgroups.
    //                Determine the right number of workgroups so that we have enough threads for all objects.
    // delete this ==>
    cullPipelineNode.compute_threads = (64 + boundingBoxes.size());
    // <==
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{

    // This code should -for the most part- be familiar from the hello_projections task c;
    Scene &        activeScene = app.scenes.list[app.active_scene];
    Array<Camera> &cameras     = app.cameras;

    glm::mat4 view(1);
    glm::mat4 proj(1);

    auto &cam = app.cameras.last();
    auto &camobj = activeScene.objects[cam.objIdx];
    auto &model  = activeScene.transformations[camobj.transformationIdx];


    if(ImGui::Begin("Properties")) {
        ImGui::Separator();
        if(ImGui::Button("Cull from Here")) {
            auto &mainCam       = app.cameras[0];
            auto &mainCamObj    = activeScene.objects[mainCam.objIdx];
            auto &mainCamModel  = activeScene.transformations[mainCamObj.transformationIdx];
            model       = mainCamModel;
            cam.fov     = mainCam.fov;
            cam.near    = mainCam.near;
            cam.far     = mainCam.far;
        }
    }
    ImGui::End();


    view = glm::inverse(model);
    proj = glm::perspective(glm::radians(cam.fov),
                            float(cam.res.x) / float(cam.res.y),
                            cam.near,
                            cam.far);
    {
        BufferMapper mapper(
                graph.getBufferNode("second_camera").buffers[idx]);
        std::memcpy(mapper.data, &view, sizeof(glm::mat4));
        std::memcpy((uint8_t *)mapper.data + sizeof(glm::mat4),
                    &proj,
                    sizeof(glm::mat4));
    }
}
}
