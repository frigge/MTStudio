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

Texture aperture_tx;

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

	// TODO Temporary hack to load a .raw file.
	auto filehandle = fopen(
	    "D:/diffraction/mtstudio/resources/"
	    "4phaseTargetFresnel_XY_D_2048_2048_8bit_e.raw2",
	    "rb");
	if (filehandle) {
		printf("%s\n", strerror(errno));
		aperture_tx = Texture(2048, 2048, VkFormat::VK_FORMAT_R32_SFLOAT);
		unsigned char buf;
		for (int i = 0; i < 2048 * 2048; i++) {
			assert(fread(&buf, 1, 1, filehandle) > 0);
			((float *)aperture_tx.data())[i] = float(buf) / 256;
		}
		fclose(filehandle);
		apertureImageNode.width  = aperture_tx.width();
		apertureImageNode.height = aperture_tx.height();
		apertureImageNode.format = vk::Format::eR32Sfloat;
		apertureImageNode.create(&graph, &renderer);
		RenderGraph::uploadTexture(
		    &renderer, aperture_tx, graph.imageStore[apertureImageNode.idx[0]]);
	} else {
		aperture_tx = Texture{apertureImageNode.width,
		                      apertureImageNode.height,
		                      VK_FORMAT_R32_SFLOAT};

		apertureImageNode.create(&graph, &renderer);
		auto *data = (float *)aperture_tx.data();
		for (uint32_t i = 0; i < aperture_tx.size() / sizeof(float); ++i) {
			data[i] = 0.f;
		}
		RenderGraph::uploadTexture(
		    &renderer, aperture_tx, graph.imageStore[apertureImageNode.idx[0]]);
	}

	//init aperture cdf and tmp_cdf images
	auto &pdfImageNode    = graph.getImageNode("aperture_cdf/cdf_images/pdf");
	auto &cdfImageNode    = graph.getImageNode("aperture_cdf/cdf_images/cdf");
	auto &tmpcdfImageNode = graph.getImageNode("aperture_cdf/cdf_images/cdf_tmp");

	auto &hologramPDFImageNode = graph.getImageNode("hologram_recording/hologram_cdf_images/pdf");
	auto &hologramCDFImageNode = graph.getImageNode("hologram_recording/hologram_cdf_images/cdf");
	auto &specleAccImageNode   = graph.getImageNode("hologram_recording/specle_accumulation");
	auto &hologramCDFTMPImageNode =
	    graph.getImageNode("hologram_recording/hologram_cdf_images/cdf_tmp");

	uint32_t w = apertureImageNode.width;
	uint32_t h = apertureImageNode.height;

	pdfImageNode.width     = w;
	pdfImageNode.height    = h;
	cdfImageNode.width     = w;
	cdfImageNode.height    = h + 1;
	tmpcdfImageNode.width  = w;
	tmpcdfImageNode.height = h + 1;
	specleAccImageNode.width  = w;
	specleAccImageNode.height = h;

	hologramPDFImageNode.width     = w;
	hologramPDFImageNode.height    = h;
	hologramCDFImageNode.width     = w;
	hologramCDFImageNode.height    = h + 1;
	hologramCDFTMPImageNode.width  = w;
	hologramCDFTMPImageNode.height = h + 1;
}

void reset_aperture_image(RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          const char *        aperture_image_name,
                          float               fill_value)
{
	auto &imageNode = graph.getImageNode(aperture_image_name);
	auto *data      = (float *)aperture_tx.data();
	for (uint32_t i = 0; i < aperture_tx.size() / sizeof(float); ++i) {
		data[i] = fill_value;
	}
	RenderGraph::uploadTexture(
	    &renderer, aperture_tx, graph.imageStore[imageNode.idx[0]]);
}

void aperture_image_gui(App &               app,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const char *        aperture_image_name,
                        bool *              importance_sampling)
{
	auto &       imageNode  = graph.getImageNode(aperture_image_name);
	intptr_t     descIdx    = graph.descriptorSetNodeMap[aperture_image_name];
	static float fill_value = 0.f;
	ImGui::DragFloat("Fill Value", &fill_value, 0.01f, 0.f, 1.0f);
	if (ImGui::Button("Reset Image")) {
		reset_aperture_image(graph, renderer, aperture_image_name, fill_value);
		if (*importance_sampling)
			enable_aperture_cdf_computation(graph, renderer, true);
		app.reset = true;
	}
	auto   clicked = ImGui::InvisibleButton("Image", ImVec2(256, 256));
	ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
	auto   rect_size = glm::vec2(rect.Max) - glm::vec2(rect.Min);
	auto * drawList  = ImGui::GetWindowDrawList();
	drawList->AddImage((ImTextureID)descIdx, rect.Min, rect.Max);
	static int real_cursor_radius = 4;
	if (ImGui::IsItemHovered()) {
		drawList->AddCircle(ImGui::GetMousePos(),
		                    real_cursor_radius,
		                    IM_COL32(0, 0, 0, 255), 32, 2.f);
		drawList->AddCircle(ImGui::GetMousePos(),
		                    real_cursor_radius,
		                    IM_COL32(255, 255, 255, 255), 32, 1.f);
	}

	float      px_size       = imageNode.width / rect_size.x;
	int        cursor_radius = real_cursor_radius * px_size;
	glm::vec2  mpos          = ImGui::GetMousePos();
	glm::vec2  rmin          = rect.Min;
	glm::ivec2 image_mouse_px =
	    glm::ivec2(glm::vec2(mpos.x - rmin.x, mpos.y - rmin.y) * px_size);

	if (ImGui::IsAnyMouseDown() && ImGui::IsItemHovered()) {
		auto *data = (float *)aperture_tx.data();
		for (uint32_t y = 0; y < cursor_radius * 2; ++y) {
			for (uint32_t x = 0; x < cursor_radius * 2; ++x) {
				glm::ivec2 relative_cursor_px =
				    glm::ivec2(x, y) - glm::ivec2(cursor_radius);
				if (glm::length(glm::vec2(relative_cursor_px)) <
				    (cursor_radius)) {
					glm::ivec2 px  = image_mouse_px + relative_cursor_px;
					int        idx = int(px.y) * imageNode.width + int(px.x);
					if (px.x < 0 || px.y < 0 || px.x >= imageNode.width ||
					    px.y >= imageNode.height)
						continue;
					if (ImGui::IsMouseDown(0)) {
						auto v    = data[idx];
						data[idx] = std::min(1.f, v + fill_value);
					} else {
						auto v    = data[idx];
						data[idx] = std::max(0.f, v - fill_value);
					}
				}
			}
		}
		RenderGraph::uploadTexture(
		    &renderer, aperture_tx, graph.imageStore[imageNode.idx[0]]);

		if (*importance_sampling)
			enable_aperture_cdf_computation(graph, renderer, true);
		app.reset = true;
	}
	ImGui::DragInt(
	    "Cursor Radius", &real_cursor_radius, 1, 1, imageNode.width / 2);

	app.reset |= ImGui::Checkbox("Importance Samplig", importance_sampling);
}
