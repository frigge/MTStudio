#include "renderer.h"
#include "rendergraph_parser.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "vk_fft.h"

Texture aperture_tx;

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
                        const char *        aperture_image_name)
{
	auto &       imageNode  = graph.getImageNode(aperture_image_name);
	intptr_t     descIdx    = graph.descriptorSetNodeMap[aperture_image_name];
	static float fill_value = 0.f;
	ImGui::DragFloat("Fill Value", &fill_value, 0.01f, 0.f, 1.0f);
	if (ImGui::Button("Reset Image")) {
		reset_aperture_image(graph, renderer, aperture_image_name, fill_value);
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
}

void init_fft_test(App &app, RenderGraph::Graph &graph, Renderer &renderer)
{
	auto &imageNode = graph.getImageNode("fft_in");
	// TODO Temporary hack to load a .raw file.
	const char *filename =
	    "../resources/"
	    "FireBellyFrog_XY_D_2048_2048_8bit_e.raw";
	auto filehandle = fopen(filename, "rb");
	if (filehandle) {
		auto aperture_tx = Texture(2048, 2048, VkFormat::VK_FORMAT_R32_SFLOAT);
		unsigned char buf;
		for (int i = 0; i < 2048 * 2048; i++) {
			assert(fread(&buf, 1, 1, filehandle) > 0);
			((float *)aperture_tx.data())[i] = float(buf) / 256;
		}
		fclose(filehandle);
		imageNode.width  = aperture_tx.width();
		imageNode.height = aperture_tx.height();
		imageNode.format = vk::Format::eR32Sfloat;
		imageNode.create(&graph, &renderer);
		RenderGraph::uploadTexture(
		    &renderer, aperture_tx, graph.imageStore[imageNode.idx[0]]);
	}

	aperture_tx =
	    Texture{imageNode.width, imageNode.height, VK_FORMAT_R32_SFLOAT};
	auto *data = (float *)aperture_tx.data();
	for (uint32_t i = 0; i < aperture_tx.size() / sizeof(float); ++i) {
		data[i] = 0.f;
	}
	// init_aperture_image(app, graph, renderer, "fft_in");
	app.gui_callbacks.push_back(
	    {[&app, &graph, &renderer]() {
		     aperture_image_gui(app,
		                        graph,
		                        renderer,
		                        "fft_in");
		     return false;
	     },
	     GuiCallbackType::PROPERTIES});
}

extern "C" {
void MT_DLL_EXPORT init(App &               app,
                        GLFWwindow *        window,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const SceneConfig & cfg);

void MT_DLL_EXPORT update(RenderGraph::Graph &graph,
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

void update(RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
}
}
