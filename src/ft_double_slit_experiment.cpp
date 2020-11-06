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

#include "wave_optics.h"

namespace
{

struct alignas(16) Aperture
{
	glm::vec4 right{1, 0, 0, 0.0};
	glm::vec4 up{0, 1, 0, 0.0};
	glm::vec4 normal{0, 0, 1, 0.0};
	glm::vec4 pos{0, 0, 0.4, 1.0};
	float     width{1.5};
	float     height{1.5};
};


struct Settings
{
	Aperture       gpu_aperture_settings;
} settings;

void downloadData(const Renderer &renderer, Image &img, int row, float *data)
{
	size_t size = img.width * 1 * img.depth * 4;
	Buffer stagingBuffer(VmaVulkanAllocation{renderer.ctx.vma_allocator},
	                     size * sizeof(float),
	                     vk::BufferUsageFlagBits::eTransferDst,
	                     Buffer::host_visible_flags);

	{
		OneShotCommandBuffer cmd{renderer.ctx.dev,
		                         renderer.ctx.commandPool,
		                         renderer.ctx.graphicsQueue};
		auto                 prev_layout = img.layout;
		img.setLayout(cmd.cmd, vk::ImageLayout::eTransferSrcOptimal);

		vk::BufferImageCopy copyRegion;
		copyRegion.setBufferOffset(0)
		    .setImageOffset({0, row, 0})
		    .setImageExtent({img.width, 1, 1})
		    .imageSubresource.setAspectMask(vk::ImageAspectFlagBits::eColor)
		    .setLayerCount(1);

		cmd.cmd.copyImageToBuffer(
		    img.image, img.layout, stagingBuffer.ref.vkbuffer, {copyRegion});

		img.setLayout(cmd.cmd, prev_layout);
	}
	{
		BufferMapper mapper(renderer.ctx.dev, stagingBuffer);
		for (uint32_t i = 0; i < img.width; ++i) {
			glm::vec4 px = ((glm::vec4 *)mapper.data)[i];
			data[i]      = (px.x + px.y + px.z) / 3.f;
		}
	}
}

Texture aperture_tx;


void ft_reset_aperture_image(RenderGraph::Graph &graph,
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
void aperture_editor_gui(App &               app,
                         RenderGraph::Graph &graph,
                         Renderer &          renderer,
                         const char *        aperture_image_name)
{
	auto &       imageNode  = graph.getImageNode(aperture_image_name);
	intptr_t     descIdx    = graph.descriptorSetNodeMap[aperture_image_name];
	static float fill_value = 0.f;
	ImGui::DragFloat("Fill Value", &fill_value, 0.01f, 0.f, 1.0f);
	if (ImGui::Button("Reset Image")) {
		ft_reset_aperture_image(
		    graph, renderer, aperture_image_name, fill_value);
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
		                    IM_COL32(0, 0, 0, 255),
		                    32,
		                    2.f);
		drawList->AddCircle(ImGui::GetMousePos(),
		                    real_cursor_radius,
		                    IM_COL32(255, 255, 255, 255),
		                    32,
		                    1.f);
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
		app.reset = true;
	}
	ImGui::DragInt(
	    "Cursor Radius", &real_cursor_radius, 1, 1, imageNode.width / 2);
}

}  // namespace


void init_double_slit_test(App &               app,
                           GLFWwindow *        window,
                           RenderGraph::Graph &graph,
                           Renderer &          renderer,
                           const SceneConfig & cfg)
{

	auto &apertureSettingsNode = graph.getBufferNode("aperture_settings");
	apertureSettingsNode.size += sizeof(Aperture);

	if (graph.imageNodeMap.contains("debug")) {
		auto &debugImage  = graph.getImageNode("debug");
		debugImage.width  = renderer.ctx.swapchain.width;
		debugImage.height = renderer.ctx.swapchain.height;
	}

	auto &apertureImageNode = graph.getImageNode("aperture");

	auto &spectralLightBufferNode = graph.getBufferNode("spectral_lights");
	spectralLightBufferNode.size  = sizeof(SpectralLight) * MAX_LIGHTS;
	spectralLightBufferNode.create(&renderer);
	{
		BufferMapper   mapper(renderer.ctx.dev,
                            spectralLightBufferNode.buffers[0]);
		SpectralLight *data = (SpectralLight *)mapper.data;
		data[0]             = SpectralLight();
	}


	uint32_t compute_threads = apertureImageNode.width * apertureImageNode.height;
	graph.getPipelineNode("aperture_diffraction/pipe").compute_threads =
	    compute_threads;
	graph.getPipelineNode("aperture_partitioning/pipe").compute_threads =
	    compute_threads;

	{
		auto &apertureImageNode = graph.getImageNode("aperture");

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
	app.update_callbacks.push_back(
	    [](RenderGraph::Graph &graph, Renderer &renderer, uint32_t i, float) {
		    {
			    BufferMapper mapper(
			        renderer.ctx.dev,
			        graph.getBufferNode("quad_locations").buffers[i]);
			    *((uint32_t *)mapper.data) = 0;
		    }
	    });
	auto &partNode      = graph.getRenderPassNode("aperture_partitioning/rp");
	//TODO
	// partNode.customDraw = [&partNode](RenderGraph::Graph *graph,
	//                                   Renderer *          renderer,
	//                                   uint32_t            i) {
	// 	uint32_t renderPassIdx = graph->renderPassNodeMap[partNode.name];
	// 	auto &   pass          = renderer->passes[renderPassIdx];
	// 	auto     cmd           = pass.beginSubCommandBuffer(i);
	// 	partNode.preTransitions(graph, renderer, i);
	// 	for (uint32_t pipelineIdx : partNode.pipelines) {
	// 		auto &pipelineNode = graph->pipelineNodes[pipelineIdx];
	// 		auto &pipeline     = renderer->computePipelines[pipelineNode.idx];
	// 		for (uint32_t lvl = 0; lvl < 8; lvl++) {
	// 			cmd.pushConstants(*pipeline.pipelineLayout,
	// 			                  vk::ShaderStageFlagBits::eCompute,
	// 			                  0,
	// 			                  sizeof(uint32_t),
	// 			                  &lvl);
	// 			pipelineNode.execute(
	// 			    graph, renderer, i, cmd, partNode.width, partNode.height);
	// 		}
	// 	}
	// 	partNode.postTransitions(graph, renderer, i);
	// 	cmd.end();
	// };

	app.gui_callbacks.push_back({[&renderer, &graph, &app]() {
		    if (ImGui::CollapsingHeader("Kinoform")) {
			    aperture_editor_gui(
			        app, graph, renderer, "aperture");
		    }
				if (ImGui::CollapsingHeader("Aperture")) {
			    app.reset |= ImGui::DragFloat3(
			        "Location",
			        (float *)&settings
			            .gpu_aperture_settings.pos);
			    app.reset |= ImGui::DragFloat(
			            "Width",
			            (float *)&settings.gpu_aperture_settings.width, 0.01f);
			    app.reset |= ImGui::DragFloat(
			        "Height", (float *)&settings.gpu_aperture_settings.height, 0.01f);
		    }
				if (ImGui::CollapsingHeader("Light")) {
			    {
				    auto &spectralLightBufferNode =
				        graph.getBufferNode("spectral_lights");
				    BufferMapper   mapper(renderer.ctx.dev,
                                        spectralLightBufferNode.buffers[0]);
				    SpectralLight *data = (SpectralLight *)mapper.data;
				    app.reset |= ImGui::DragFloat("Wavelength", &data[0].wavelength_mean, 0.01f);
			    }
				}
		    return true;
	    },
	    GuiCallbackType::PROPERTIES});

	app.update_callbacks.push_back(
	    [](RenderGraph::Graph &graph, Renderer &renderer, uint32_t idx, float) {
		    /*{
			    glm::mat4 transformation = glm::translate(glm::identity<glm::mat4>(), glm::vec3(0, 0, 0.1));
			    settings.gpu_aperture_settings.right  = transformation[0];
			    settings.gpu_aperture_settings.up     = transformation[1];
			    settings.gpu_aperture_settings.normal = transformation[2];
			    settings.gpu_aperture_settings.pos    = transformation[3];
		    }*/

		    {
			    auto &apertureSettingsNode =
			        graph.getBufferNode("aperture_settings");
			    BufferMapper mapper(renderer.ctx.dev,
			                        apertureSettingsNode.buffers[0]);
			    std::memcpy(mapper.data,
			                &settings.gpu_aperture_settings,
			                sizeof(Aperture));
		    }

	    });
}

extern "C" {
void MT_DLL_EXPORT init(App &               app,
                        GLFWwindow *        window,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const SceneConfig & cfg);

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)
{
	init_double_slit_test(app, window, graph, renderer, cfg);
}
}
