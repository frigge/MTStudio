#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "transform_hierarchy.h"

extern "C" {
void MT_DLL_EXPORT apply_transforms_to_leaves(App                &app,
                                              RenderGraph::Graph &graph,
                                              Renderer           &renderer,
                                              uint32_t            objIdx,
                                              glm::mat4  *meshTransformations,
                                              PointLight *pointLights,
                                              AreaLight  *areaLights,
                                              glm::mat4   trans);
// @EXERCISE_FN 03
void apply_transforms_to_leaves(App                &app,
                                RenderGraph::Graph &graph,
                                Renderer           &renderer,
                                uint32_t            objIdx,
                                glm::mat4          *meshTransformations,
                                PointLight         *pointLights,
                                AreaLight          *areaLights,
                                glm::mat4           trans)
{
	Scene     &scene       = app.scenes.sub(app.active_scene);
	auto      &object      = scene.objects.sub(objIdx);
	glm::mat4 &objectTrans = scene.transformations[object.idx];

	// EXERCISE_TODO update passed through transformation to gather all
	// transformations of the chain
	// @EXERCISE delete this ==>
	trans = trans * objectTrans;
	// until here <==

	// EXERCISE_TODO if this is a leaf node, update the object.dataIdx'th gpu
	// transformation.
	// @EXERCISE delete this ==>
	if (object.dataIdx != ~0u) {
		switch (object.type) {
		case SceneObjectType::MESH: {
			meshTransformations[object.dataIdx] = trans;
			break;
		}
		case SceneObjectType::POINTLIGHT: {
			glm::vec4 pos                   = pointLights[object.dataIdx].pos;
			pointLights[object.dataIdx].pos = glm::vec4(trans[3].xyz(), pos.w);
			break;
		}
		case SceneObjectType::RECTLIGHT: {
			areaLights[object.dataIdx].trans = trans;
			break;
		}
		// TODO: This should not matter - the buffer is updated once per frame
		// anyway?
		// case SceneObjectType::CAMERA: {
		//    updateCameraBuffer(app,
		//                       graph,
		//                       renderer,
		//                       app.cameras[object.dataIdx],
		//                       renderer.currentFrame);
		//    break;
		//}
		default:
			// not a leaf or simply has no geometry
			break;
		}
	}
	// until here <==

	// EXERCISE_TODO recursively pass updated transformation to all children
	// @EXERCISE delete this ==>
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
