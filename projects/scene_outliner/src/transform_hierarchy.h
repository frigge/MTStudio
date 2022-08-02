#pragma once

typedef void (*apply_transforms_to_leaves_f)(App                &app,
                                             RenderGraph::Graph &graph,
                                             Renderer           &renderer,
                                             uint32_t            objIdx,
                                             glm::mat4  *meshTransformations,
                                             PointLight *pointLights,
                                             AreaLight  *areaLights,
                                             glm::mat4   trans);

extern "C" {
void MT_DLL_EXPORT apply_transforms_to_leaves(App                &app,
                                              RenderGraph::Graph &graph,
                                              Renderer           &renderer,
                                              uint32_t            objIdx,
                                              glm::mat4  *meshTransformations,
                                              PointLight *pointLights,
                                              AreaLight  *areaLights,
                                              glm::mat4   trans);
}