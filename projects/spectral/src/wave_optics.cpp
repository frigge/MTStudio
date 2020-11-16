#include "renderer.h"
#include "rendergraph_parser.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "glm/gtc/type_ptr.hpp"
#include "img_io.h"

#include "ImGuizmo.h"
#include "gui.h"

#ifdef WIN32
	#include <filesystem>
#else
	#include <experimental/filesystem>
#endif
#include <fstream>

#include "defer.h"
#include "deferred_rendering.h"
#include "cdf_computation.h"

#include "wave_optics.h"

void spectral_gui(App &                    app,
                  Renderer &               renderer,
                  RenderGraph::BufferNode &lightBufferNode,
                  SpectralSettings &       spectral)
{
	if (lightBufferNode.buffers.empty()) {
		fprintf(stderr, "ERROR: spectral light buffer is not initialized\n");
		assert(false);
		exit(EXIT_FAILURE);
	}
	if (ImGui::CollapsingHeader("Spectral Light Settings")) {
		auto &scene = app.scenes[app.active_scene];
		app.reset |= ImGui::SliderInt("phase_bins", &spectral.phase_bins, 1, 8);
		app.reset |= ImGui::DragInt(
		    "phase_samples", &spectral.phase_samples, 1.f, 0, 1 << 15);
		app.reset |= ImGui::DragInt(
		    "wave_magnitude", &spectral.wave_magnitude, 1, 0, 15);
		BufferMapper mapper(renderer.ctx.dev, lightBufferNode.buffers[0]);
		auto *       lights = (SpectralLight *)mapper.data;
		for (uint32_t i = 0; i < scene.commonGPUState.numLights; ++i) {
			app.reset |= ImGui::DragFloat(
			    "phase_range", &lights[i].phase_range, 0.1f, 0.0f, 2.f * PI);
			app.reset |= ImGui::SliderFloat(
			    "wavelength_mean", &lights[i].wavelength_mean, 0.4f, 0.7f);
			app.reset |= ImGui::SliderFloat("wavelength_deviation",
			                                &lights[i].wavelength_deviation,
			                                0.0f,
			                                0.3f);
		}
	}
}

struct WaveOpticMaterial
{
	float scale;
	float height;
};

void enable_hologram_camera(RenderGraph::Graph &graph,
                            Renderer &          renderer,
                            bool                enable)
{
	renderer
	    .passes
	        [graph.renderPassNodeMap["hologram_view/gbuffer"]]
	    .enabled = enable;
	renderer
	    .passes
	        [graph.renderPassNodeMap["hologram_deferred/rp"]]
	    .enabled = enable;
	renderer
	    .passes
	        [graph.renderPassNodeMap["hologram_geometry_pdf/rp"]]
	    .enabled = enable;
}

void enable_aperture_cdf_computation(RenderGraph::Graph &graph,
                                     Renderer &          renderer,
                                     bool                enable)
{
	renderer
	    .passes
	        [graph.renderPassNodeMap["aperture_cdf/pdf_computation/rp"]]
	    .enabled = enable;
	renderer
	    .passes
	        [graph.renderPassNodeMap["aperture_cdf/cdf_computation/cdf_u/rp"]]
	    .enabled = enable;
	renderer
	    .passes
	        [graph.renderPassNodeMap["aperture_cdf/pdf_computation/rp"]]
	    .enabled = enable;
}

void enable_hologram_cdf_computation(RenderGraph::Graph &graph,
                                     Renderer &          renderer,
                                     bool                enable)
{
	renderer
	    .passes
	        [graph.renderPassNodeMap["compute_hologram_geometry_cdf/cdf_v/rp"]]
	    .enabled = enable;
	renderer
	    .passes
	        [graph.renderPassNodeMap["compute_hologram_geometry_cdf/cdf_u/rp"]]
	    .enabled = enable;
}

void init_aperture_image(App &               app,
                         RenderGraph::Graph &graph,
                         Renderer &          renderer,
                         const char *        aperture_image_name)
{
	auto &apertureImageNode = graph.getImageNode(aperture_image_name);
	aperture_tx             = Texture{apertureImageNode.width,
                          apertureImageNode.height,
                          VK_FORMAT_R32_SFLOAT};

	apertureImageNode.create(&graph, &renderer);
	auto *data = (float *)aperture_tx.data();
	for (uint32_t i = 0; i < aperture_tx.size() / sizeof(float); ++i) {
		data[i] = 0.f;
	}
	RenderGraph::uploadTexture(
	    &renderer, aperture_tx, graph.imageStore[apertureImageNode.idx[0]]);

	// init aperture cdf and tmp_cdf images
	auto &pdfImageNode = graph.getImageNode("aperture_cdf/cdf_images/pdf");
	auto &cdfImageNode = graph.getImageNode("aperture_cdf/cdf_images/cdf");
	auto &tmpcdfImageNode =
	    graph.getImageNode("aperture_cdf/cdf_images/cdf_tmp");

	auto &hologramPDFImageNode =
	    graph.getImageNode("hologram_recording/hologram_cdf_images/pdf");
	auto &hologramCDFImageNode =
	    graph.getImageNode("hologram_recording/hologram_cdf_images/cdf");
	auto &specleAccImageNode =
	    graph.getImageNode("hologram_recording/specle_accumulation");
	auto &hologramCDFTMPImageNode =
	    graph.getImageNode("hologram_recording/hologram_cdf_images/cdf_tmp");

	uint32_t w = apertureImageNode.width;
	uint32_t h = apertureImageNode.height;

	pdfImageNode.width        = w;
	pdfImageNode.height       = h;
	cdfImageNode.width        = w;
	cdfImageNode.height       = h + 1;
	tmpcdfImageNode.width     = w;
	tmpcdfImageNode.height    = h + 1;
	specleAccImageNode.width  = w;
	specleAccImageNode.height = h;

	hologramPDFImageNode.width     = w;
	hologramPDFImageNode.height    = h;
	hologramCDFImageNode.width     = w;
	hologramCDFImageNode.height    = h + 1;
	hologramCDFTMPImageNode.width  = w;
	hologramCDFTMPImageNode.height = h + 1;
}
