#include "renderer.h"
#include "rendergraph_parser.h"

#include "scene_config.h"
#include "scene_config_parser.h"
#include <fstream>
#ifdef WIN32
#include <filesystem>
#else
#include <experimental/filesystem>
#endif

#include "cdf_computation.h"

#include "vk_fft.h"

namespace {
struct GPUSettings
{
	float dist          = 0.f;
	float aperture_size = 1.f;
	float lambda        = .65f;
	float lowpass       = 1024;
} gpuSettings;

struct Settings
{
	int max_steps = 0;
} settings;

struct RadianceSettings
{
	float range_start = 0.f;
	float range_end = 1.f;
} radianceSettings;

Texture aperture_tx;

void load_from_file(RenderGraph::Graph &graph,
                    Renderer &          renderer,
                    const char *        aperture_image_name,
                    const char *        filename,
                    Vec2i               requested_size)
{
	auto &imageNode  = graph.getImageNode(aperture_image_name);
	std::ifstream file(filename, std::ostream::binary | std::ios_base::ate);
	if (file) {
		size_t size = file.tellg();
		file.seekg(0);
		auto aperture_tx =
		    Texture(imageNode.width, imageNode.height, VK_FORMAT_R32_SFLOAT);
		int w = requested_size.x;
		int h = requested_size.y;
		Array<uint8_t> data;
		data.resize(w * h);
		file.read((char *)data.begin(), w * h);
		auto tx_data = (float *)aperture_tx.data();
		if (w == imageNode.width && h == imageNode.height) {
			for (uint32_t i = 0; i < w * h; ++i) {
				tx_data[i] = float(data[i]) / 255;
			}
		} else {
			for (uint32_t y = 0; y < imageNode.height; ++y) {
				for (uint32_t x = 0; x < imageNode.width; ++x) {
					glm::ivec2 coord(float(x) / imageNode.width * w,
					                 float(y) / imageNode.height * h);
					tx_data[y * imageNode.width + x] =
					    float(data[coord.y * w + coord.x]) / 255;
				}
			}
		}
		RenderGraph::uploadTexture(
		    &renderer, aperture_tx, graph.imageStore[imageNode.idx[0]]);
	}
}

void fileDialog(bool *open, String *filepath)
{
#ifdef WIN32
	namespace fs = std::filesystem;
#else
	namespace fs = std::experimental::filesystem;
#endif
	ImGui::Begin("Open");
	ImGui::ListBoxHeader("Files", ImGui::GetWindowSize() - Vec2f(0, 40));
	static fs::path current_path = ".";
	static fs::path selected_file = "";
	if (ImGui::Selectable("..")) {
		current_path = current_path / "..";

	}

	for (const auto &p : fs::directory_iterator(current_path)) {
		char fpath[256];
#ifdef WIN32
		wcstombs(fpath, fs::path(p).filename().c_str(), 256);
#else
		strcpy(fpath, fs::path(p).filename().c_str());
#endif
		if (ImGui::Selectable(fpath,
		                      fs::path(p) == current_path) ||
		    fs::path(p) == selected_file) {
			if (fs::is_directory(p)) {
				current_path = p;
			} else {
				selected_file = p;
				if (ImGui::IsMouseDoubleClicked(0)) {
					*open     = false;
#ifdef WIN32
					wcstombs(fpath, fs::path(p).c_str(), 256);
					*filepath = String(fpath);
#else
					*filepath = String(fs::path(p).c_str());
#endif
				}
			}
		}
	}

	ImGui::ListBoxFooter();
	if (ImGui::Button("Close")) {
		*open = false;
	}

	ImGui::End();
}

void aperture_image_gui(App &               app,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const char *        aperture_image_name)
{
	auto &       imageNode  = graph.getImageNode(aperture_image_name);
	intptr_t     descIdx    = graph.descriptorSetNodeMap["aperture"];
	static String filename =
		"../resources/"
		"FireBellyFrog_XY_D_2048_2048_8bit_e.raw";
	filename.resize(256);
	ImGui::InputText("filename", filename.begin(), filename.capacity());
	static bool open = false;
	if (ImGui::Button("..."))
	{
		open = true;
	}
	if (open) {
		fileDialog(&open, &filename);
	}
	static Vec2i size{2048, 2048};
	ImGui::DragInt2("size", (int*)&size, 1, 1, 1 << 16);
	if (ImGui::Button("Load From File")) {
		load_from_file(graph, renderer, aperture_image_name, filename.begin(), size);
		app.reset = true;
	}
	
	static bool  sine_u     = true;
	if (ImGui::RadioButton("Sine U", sine_u)) {
			sine_u = true;
	}
	ImGui::SameLine();
	if (ImGui::RadioButton("Sine V", !sine_u)) {
			sine_u = false;
	}

	static float frequency = 1;
	ImGui::DragFloat("f", &frequency);
	ImGui::SameLine();
	if (ImGui::Button("Sine Wave")) {
		auto &imageNode = graph.getImageNode(aperture_image_name);
		auto *data      = (float *)aperture_tx.data();
		glm::vec2 size(aperture_tx.width(), aperture_tx.height());
		for (uint32_t i = 0; i < aperture_tx.size() / sizeof(glm::vec2); ++i) {
			glm::vec2 coord(i % int(size.x), i / size.x);
			glm::vec2 uv = coord / size;
			data[i]      = sin(2.f * PI * frequency * (sine_u ? uv.x : uv.y));
		}
		RenderGraph::uploadTexture(
			&renderer, aperture_tx, graph.imageStore[imageNode.idx[0]]);
		app.reset = true;
	}
	static float fill_value = 0.f;
	ImGui::DragFloat("Fill", &fill_value, 0.01f, 0.f, 1.0f);
	ImGui::SameLine();
	if (ImGui::Button("Reset")) {
		auto &imageNode = graph.getImageNode(aperture_image_name);
		auto *data      = (float *)aperture_tx.data();
		for (uint32_t i = 0; i < aperture_tx.size() / sizeof(float); ++i) {
			data[i] = fill_value;
		}
		RenderGraph::uploadTexture(
		    &renderer, aperture_tx, graph.imageStore[imageNode.idx[0]]);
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

		app.reset = true;
	}
	ImGui::DragInt(
	    "Cursor Radius", &real_cursor_radius, 1, 1, imageNode.width / 2);

	static bool inverse = true;
	if (ImGui::Checkbox("Forward + Inverse", &inverse)) {
		renderer.passes[graph.renderPassNodeMap["ifft_test/fft_pass"]].enabled =
		    inverse;

		RenderGraph::create_layout_transitions(graph, graph.queues[0]);
        // TODO With the removal of RenderPassNode::defaultDraw, this vanishes/breaks
        //graph.fillCommandBuffers(&renderer);
        // TODO This might not be safe to use!!
        { // Mark all RenderPasses as uninitialized.
            for(uint32_t rpIdx = 0; rpIdx < graph.renderPassNodes.size(); ++rpIdx) {
                for(int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
                    renderer.passes[rpIdx].commandBuffers[i].reset();
                }
            }
        }
		app.reset = true;
	}
}

void init_fft_test(App &app, RenderGraph::Graph &graph, Renderer &renderer)
{
	auto &settingsBuffer = graph.getBufferNode("settings");
	settingsBuffer.size = sizeof(gpuSettings);

	auto &radianceSettingsBuffer = graph.getBufferNode("radiance_settings");
	radianceSettingsBuffer.size = sizeof(radianceSettings);

	// app.default_output = "output_radiance";
	auto &imageNode = graph.getImageNode("fft_images/in");
	aperture_tx =
	    Texture{imageNode.width, imageNode.height, VK_FORMAT_R32G32_SFLOAT};
	auto *data = (float *)aperture_tx.data();
	std::memset(data, 0, aperture_tx.size());
	// app.gui_callbacks.push_back(
	//     {[&app, &graph, &renderer]() {
	// 		 if (ImGui::CollapsingHeader("settings")) {
	// 			 app.reset |= ImGui::DragFloat("distance", &gpuSettings.dist, 0.01f);
	// 			 app.reset |= ImGui::DragFloat("aperture_size", &gpuSettings.aperture_size, 0.01f);
	// 			 app.reset |= ImGui::DragFloat("lambda", &gpuSettings.lambda, 0.01f, 0.2f, .8f);
	// 		     app.reset |= ImGui::DragFloat(
	// 		         "range_start", &radianceSettings.range_start, 0.1f, 0.f);
	// 		     app.reset |= ImGui::DragFloat("range_end",
	// 		                                   &radianceSettings.range_end,
	// 		                                   0.1f,
	// 		                                   radianceSettings.range_start);
	// 		     app.reset |= ImGui::SliderInt(
	// 		         "maxSteps", &settings.max_steps, 0, 16);
	// 			 app.reset |= ImGui::DragFloat("lowpass", &gpuSettings.lowpass, 1.f, 1.0f, 1024.f);
	// 	     }
	// 	     if (ImGui::CollapsingHeader("aperture")) {
	// 		     aperture_image_gui(app, graph, renderer, "aperture");
	// 	     }
	// 	     return false;
	//      },
	//      GuiCallbackType::PROPERTIES});
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx)
{
	{
		auto &settingsBuffer = graph.getBufferNode("settings");
		BufferMapper mapper(settingsBuffer.buffers[idx]);
		std::memcpy(mapper.data, &gpuSettings, sizeof(gpuSettings));
	}
	{
		auto &settingsBuffer = graph.getBufferNode("radiance_settings");
		BufferMapper mapper(settingsBuffer.buffers[idx]);
		std::memcpy(mapper.data, &radianceSettings, sizeof(radianceSettings));
	}

	auto s = app.commonGPUState.s;
	bool enabled_changed =
	    RenderGraph::enable_renderpass(graph, renderer, "init/rp", s == 0);
	enabled_changed |= RenderGraph::enable_renderpass(
	    graph, renderer, "update/rp", s > 0 && s < settings.max_steps);

	for (const char *name : {"propagation/rp",
	                         "copy_in/fft_in/rp",
	                         "copy_out/fft_out/rp",
	                         "upscale/upscale",
	                         "zero_padding/zero_pad",
	                         "ifft_test/fft_pass",
	                         "lowpass/rp",
	                         "fft_test/fft_pass"}) {
		enabled_changed |= RenderGraph::enable_renderpass(
		    graph, renderer, name, s < settings.max_steps);
	}

	if (enabled_changed) {
		// TODO too lazy to find the renderpasses i actually need to re
		// record, so just re record everything. For each image that is
		// used in this renderpass the set of transitions in the previous
		// and next renderpass have potentially changed

		// TODO With the removal of RenderPassNode::defaultDraw, this vanishes/breaks.
        //for (auto &node : graph.renderPassNodes) {
		//	node.fillCommandBuffer(&graph, &renderer, idx);
		//}
        // TODO This might not be safe to use!!
        { // Mark all RenderPasses as uninitialized.
            for(uint32_t rpIdx = 0; rpIdx < graph.renderPassNodes.size(); ++rpIdx) {
                for(int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
                    renderer.passes[rpIdx].commandBuffers[i].reset();
                }
            }
        }
	}
}
}

extern "C" {
void MT_DLL_EXPORT init(App &               app,
                        GLFWwindow *        window,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const SceneConfig & cfg);

void MT_DLL_EXPORT update(App &               app,
                          RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          uint32_t            idx,
                          float               delta);

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)
{
	init_fft_test(app, graph, renderer);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	update(app, graph, renderer, idx);
}
}
