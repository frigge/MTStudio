#pragma once
#include "rendergraph.h"
#include "scene_config.h"

extern "C" {
void MT_DLL_EXPORT updateCameraBuffer(App &app,
                                      RenderGraph::Graph &graph,
                                      Renderer &renderer,
                                      const Camera &cam,
                                      uint32_t idx);

void MT_DLL_EXPORT apply_transforms_to_leaves(App &               app,
                                              RenderGraph::Graph &graph,
                                              Renderer &          renderer,
                                              uint32_t            objIdx,
                                              glm::mat4 * meshTransformations,
                                              PointLight *pointLights,
                                              AreaLight * areaLights,
                                              glm::mat4   trans);
}
