#pragma once

struct FFTSettings
{
	uint32_t tile_size = 1024;
	bool zero_padding = false;
};

void enable_fft_computation(RenderGraph::Graph &graph, Renderer &renderer);
void init_fft_computation(RenderGraph::Graph &graph, Renderer &renderer);
