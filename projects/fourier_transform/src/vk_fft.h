#pragma once

struct FFTSettings
{
	int       tile_size    = 1024;
	int       zero_padding = false;
	glm::vec2 size;
};

void enable_fft_computation(RenderGraph::Graph &graph, Renderer &renderer);
void init_fft_computation(RenderGraph::Graph &graph, Renderer &renderer);
