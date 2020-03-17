#pragma once

#include "scene_config_parser.h"

class GLFWwindow;
namespace RenderGraph
{
struct Graph;
}
struct Renderer;

void init_deferred_rendering(GLFWwindow *        window,
                             RenderGraph::Graph &graph,
                             Renderer &          renderer,
                             const SceneConfig & cfg);
