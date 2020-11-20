#pragma once

#include "scene_config_parser.h"

class GLFWwindow;
namespace RenderGraph
{
struct Graph;
}
struct Renderer;

struct SpectralSettings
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

void init_surface_diffraction(App &               app,
                              GLFWwindow *        window,
                              RenderGraph::Graph &graph,
                              Renderer &          renderer,
                              const SceneConfig & cfg);

void init_aperture_image(App &               app,
                         RenderGraph::Graph &graph,
                         Renderer &          renderer,
                         const char *        aperture_image_name);

void aperture_image_gui(App &               app,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const char *        aperture_image_name,
                        bool *              importance_sampling);

void spectral_gui(App &                    app,
                  Renderer &               renderer,
                  RenderGraph::BufferNode &lightBufferNode,
                  SpectralSettings &       spectral);
