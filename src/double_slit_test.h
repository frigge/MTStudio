#pragma once

#include "scene_config_parser.h"

class GLFWwindow;
namespace RenderGraph
{
struct Graph;
}
struct Renderer;

void init_double_slit_test(GLFWwindow *        window,
                           RenderGraph::Graph &graph,
                           Renderer &          renderer,
                           const SceneConfig & cfg);

void init_surface_diffraction(GLFWwindow *        window,
                              RenderGraph::Graph &graph,
                              Renderer &          renderer,
                              const SceneConfig & cfg);
