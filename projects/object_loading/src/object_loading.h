#pragma once

#include "rendergraph.h"
#include "scene_config.h"


extern "C" {

void MT_DLL_EXPORT apply_transforms_to_leafs(App &               app,
                                             RenderGraph::Graph &graph,
                                             Renderer &          renderer,
                                             uint32_t            objIdx,
                                             glm::mat4 * meshTransformations,
                                             PointLight *pointLights,
                                             glm::mat4   trans = glm::mat4(1));

bool MT_DLL_EXPORT transform_3d(App &            app,
                                const char *     label,
                                const glm::mat4 &view,
                                const glm::mat4 &proj,
                                const ImRect &   rect,
                                glm::mat4 *      mat,
                                bool             active,
                                bool *           hovered);


bool MT_DLL_EXPORT draw_3d_pos(const char *label,
                               glm::mat4   vp,
                               ImRect      rect,
                               glm::vec4   pos,
                               bool        selected,
                               bool *      hovered);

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