#pragma once

uint32_t MT_DLL_EXPORT imageComboBox(RenderGraph::Graph &graph, Renderer &renderer);

struct PointLight;


extern "C" {
void MT_DLL_EXPORT gui_init(GLFWwindow *        window,
                            RenderGraph::Graph &graph,
                            Renderer &          renderer);

void MT_DLL_EXPORT gui_begin(App &               app,
                             RenderGraph::Graph &graph,
                             Renderer &          renderer,
                             float               delta);

void MT_DLL_EXPORT gui_update(App &               app,
                              RenderGraph::Graph &graph,
                              Renderer &          renderer,
                              float               delta,
                              uint32_t            idx);

void MT_DLL_EXPORT gui_end(RenderGraph::Graph &graph,
                           Renderer &          renderer,
                           uint32_t            idx);

void MT_DLL_EXPORT captureMouse(App &app, GLFWwindow* window);

}
