#pragma once

void draw_viewport(App& app, RenderGraph::Graph& graph, Renderer &renderer);


void updateCamera(App& app,
                  GLFWwindow *        window,
                  RenderGraph::Graph &graph,
                  Renderer &          renderer,
                  float               delta,
                  float               sensitivity = 0.2f);