#pragma once

#include "scene_config_parser.h"

class GLFWwindow;
namespace RenderGraph
{
struct Graph;
}
struct Renderer;

void init_surface_diffraction(App &               app,
                              GLFWwindow *        window,
                              RenderGraph::Graph &graph,
                              Renderer &          renderer,
                              const SceneConfig & cfg);
