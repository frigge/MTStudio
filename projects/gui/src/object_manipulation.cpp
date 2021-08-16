#include "glm_include.h"
#include "rendergraph.h"
#include "object_manipulation.h"
#include "scene_config.h"
#include "scene_config_parser.h"

extern "C" {
//@EXERCISE_FN 04
void updateCameraBuffer(App &               app,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const Camera &      cam,
                        uint32_t            idx)
{
    if (app.scenes.list.empty()) return;
    auto &scene = app.scenes.sub(app.active_scene);
    auto  str   = String().format("%s/vp", scene.modulePath.begin());

    if (graph.bufferNodeMap.contains(str)) {
        auto &camobj = scene.objects[cam.objIdx];
        auto &model  = scene.transformations[camobj.transformationIdx];

        glm::mat4 view = glm::inverse(model);
        glm::mat4 proj = glm::perspective(glm::radians(cam.fov),
                                          cam.res.x / float(cam.res.y),
                                          cam.near,
                                          cam.far);

        proj[1][1] *= -1.f;

        auto &       bufferNode = graph.getBufferNode(str.begin());
        auto         device     = renderer.ctx.dev;
        BufferMapper mapper(bufferNode.buffers[idx]);
        std::memcpy(mapper.data, &view, sizeof(glm::mat4));
        std::memcpy((uint8_t *)mapper.data + sizeof(glm::mat4),
                    &proj,
                    sizeof(glm::mat4));
    }
}

//@EXERCISE_FN 03
void apply_transforms_to_leaves(App &               app,
                                RenderGraph::Graph &graph,
                                Renderer &          renderer,
                                uint32_t            objIdx,
                                glm::mat4 *         meshTransformations,
                                PointLight *        pointLights,
                                AreaLight *         areaLights,
                                glm::mat4           trans)
{
    Scene &scene       = app.scenes.sub(app.active_scene);
    auto & object      = scene.objects[objIdx];
    auto & objectTrans = scene.transformations[object.transformationIdx];

    // TODO update passed through transformation to gather all transformations of the chain
    //@EXERCISE delete this ==>
    trans = trans * objectTrans;
    // until here <==

    // TODO if this is a leaf node, update the object.dataIdx'th gpu transformation.
    //@EXERCISE delete this ==>
    if (object.dataIdx != ~0u) {
        switch (object.type) {
            case SceneObjectType::MESH: {
                meshTransformations[object.dataIdx] = trans;
                break;
            }
            case SceneObjectType::POINTLIGHT: {
			    glm::vec4 pos = pointLights[object.dataIdx].pos;
			    pointLights[object.dataIdx].pos =
			        glm::vec4(trans[3].xyz(), pos.w);
			    break;
		    }
            case SceneObjectType::RECTLIGHT: {
			    areaLights[object.dataIdx].trans = trans;
			    break;
		    }
            case SceneObjectType::CAMERA: {
                updateCameraBuffer(app,
                                   graph,
                                   renderer,
                                   app.cameras[object.dataIdx],
                                   renderer.currentFrame);
                break;
            }
            default:
                // not a leaf or simply has no geometry
                break;
        }
    }
    // until here <==

    // TODO recursively pass updated transformation to all children
    //@EXERCISE delete this ==>
    for (uint32_t childIdx : object.children) {
        apply_transforms_to_leaves(app,
                                   graph,
                                   renderer,
                                   childIdx,
                                   meshTransformations,
                                   pointLights,
                                   areaLights,
                                   trans);
    }
    // until here <==
}
}
