#pragma once

void enable_fft_computation(App &               app,
                            RenderGraph::Graph &graph,
                            Renderer &          renderer);


void init_fft(RenderGraph::Graph &         graph,
              Renderer &                   renderer,
              RenderGraph::RenderPassNode &rpNode,
              bool                         inverse);