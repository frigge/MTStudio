#pragma once

void MT_DLL_EXPORT updateCameraBuffer(App &app,
                                      RenderGraph::Graph &graph,
                                      Renderer &renderer,
                                      const Camera &cam,
                                      uint32_t idx);
void MT_DLL_EXPORT updateCamera(App& app,
                  GLFWwindow *        window,
                  RenderGraph::Graph &graph,
                  Renderer &          renderer,
                  float               delta,
                  float               sensitivity = 0.2f);