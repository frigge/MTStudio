#pragma once

#include "rendergraph.h"
#include "scene_config.h"


extern "C" {

void MT_DLL_EXPORT apply_transforms_to_leaves(App &               app,
                                              RenderGraph::Graph &graph,
                                              Renderer &          renderer,
                                              uint32_t            objIdx,
                                              glm::mat4 * meshTransformations,
                                              PointLight *pointLights,
                                              glm::mat4   trans = glm::mat4(1));


typedef void(* apply_transforms_to_leaves_fn_t)(App &               app,
                                              RenderGraph::Graph &graph,
                                              Renderer &          renderer,
                                              uint32_t            objIdx,
                                              glm::mat4 * meshTransformations,
                                              PointLight *pointLights,
                                              glm::mat4   trans);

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
}