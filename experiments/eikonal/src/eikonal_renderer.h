#pragma once
#include "scene_config_parser.h"

namespace RenderGraph
{
struct Graph;
}
struct Renderer;

void init_eikonal_renderer(App &               app,
                           GLFWwindow *        window,
                           RenderGraph::Graph &graph,
                           Renderer &          renderer,
                           const SceneConfig & cfg);
