#include "renderer.h"
#include "rendergraph_parser.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace {
	struct Paintable
	{
	    String  name;
	    Texture tx;
    } paintable;

void aperture_image_gui(App &               app,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const String &      name)
{
	if (!ImGui::CollapsingHeader("Paintable")) {
		return;
	}
	auto &       imageNode  = graph.getImageNode(name);
	intptr_t     descIdx    = graph.descriptorSetNodeMap[name];
	static float fill_value = 0.f;
	ImGui::DragFloat("Fill", &fill_value, 0.01f, 0.f, 1.0f);
	ImGui::SameLine();
	if (ImGui::Button("Reset")) {
		auto &imageNode = graph.getImageNode(name);
		auto *data      = (float *)paintable.tx.data();
		for (uint32_t i = 0; i < paintable.tx.size() / sizeof(float); ++i) {
			data[i] = fill_value;
		}
		RenderGraph::uploadTexture(
		    &renderer, paintable.tx, graph.imageStore[imageNode.idx[0]]);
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
		auto *data = (float *)paintable.tx.data();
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
		    &renderer, paintable.tx, graph.imageStore[imageNode.idx[0]]);

		app.reset = true;
	}
	ImGui::DragInt(
	    "Cursor Radius", &real_cursor_radius, 1, 1, imageNode.width / 2);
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
	//TODO remove backwards compatibility
	paintable.name = "aperture";

	for (auto node : cfg.nodes) {
		if (node.type_string != "Paintable") {
			continue;
		}

		for (auto kv : node.settings.list) {
			kv.value_parser.str = kv.value;
			if (kv.key == "name_suffix") {
				paintable.name = kv.value;
			}
		}
	}
	for (auto &imgNode : graph.imageNodes) {
		if (imgNode.name.endsWith(paintable.name)) {
			paintable.name = imgNode.name.begin();
			break;
		}
	}

	if (paintable.name.begin()) {
		auto &imageNode = graph.getImageNode(paintable.name);
		paintable.tx     = Texture{
            imageNode.width, imageNode.height, (VkFormat)imageNode.format};
	}
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	ImGui::Begin("Properties");
	aperture_image_gui(app, graph, renderer, paintable.name);
	ImGui::End();
}
}
