#pragma once

#include "scene_config_parser.h"

class GLFWwindow;
namespace RenderGraph
{
struct Graph;
}
struct Renderer;

struct alignas(16) SpectralSettings
{
	float phase_range{0.f};
	int   phase_bins{1};
	int   phase_samples{0};
	int   wave_magnitude{15};
	int   wave_samples{1};
};

struct alignas(16) SpectralLight
{
	float wavelength_mean{.65};  // red
	float wavelength_deviation{0};
};

void spectral_gui(App &                    app,
                  Renderer &               renderer,
                  RenderGraph::BufferNode &lightBufferNode,
                  SpectralSettings &       spectral);
