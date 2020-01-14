#pragma once

#include "scene_config_parser.h"

class GLFWwindow;
namespace RenderGraph
{
struct Graph;
}
struct Renderer;

void init_double_slit_test(
    GLFWwindow *        window,
    RenderGraph::Graph &graph,
    Renderer &          renderer,
    std::vector<
        std::function<void(RenderGraph::Graph &, Renderer &, uint32_t, float)>>
        &                               update_callbacks,
    std::vector<std::function<void()>> &gui_callbacks,
    const SceneConfig &                 cfg);
