#pragma once

uint32_t MT_DLL_EXPORT imageComboBox(RenderGraph::Graph &graph, Renderer &renderer);

void MT_DLL_EXPORT apply_transforms_to_leafs(App &      app,
                                             uint32_t   objIdx,
                                             glm::mat4 *gpuTransformations,
                                             glm::mat4  trans = glm::mat4(1));

bool MT_DLL_EXPORT transform_3d(App &            app,
                                const char *     label,
                                const glm::mat4 &view,
                                const glm::mat4 &proj,
                                const ImRect &   rect,
                                glm::mat4 *      mat,
                                bool             active);

#ifdef WIN32
extern "C" {
#endif //WIN32
void MT_DLL_EXPORT gui_init(GLFWwindow *        window,
                            RenderGraph::Graph &graph,
                            Renderer &          renderer);

void MT_DLL_EXPORT gui_update(App &               app,
                              GLFWwindow *        window,
                              RenderGraph::Graph &graph,
                              Renderer &          renderer,
                              float               delta,
                              uint32_t            idx);

void MT_DLL_EXPORT captureMouse(App &app, GLFWwindow *window);
#ifdef WIN32
}
#endif //WIN32

bool MT_DLL_EXPORT draw_3d_pos(const char *label, glm::mat4 vp, ImRect rect, glm::vec4 pos, bool selected);

bool MT_DLL_EXPORT picking(App &app, RenderGraph::Graph &graph, Renderer &renderer, float scale);
