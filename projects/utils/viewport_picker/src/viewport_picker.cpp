#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct
{
} settings;
}  // namespace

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
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	if (!graph.imageNodeMap.contains(app.selected_output)) return;

	auto &imgNode = graph.getImageNode(app.selected_output.begin());
	auto &img = graph.imageStore[imgNode.idx[idx]];

	Vec2f cursor = ImGui::GetMousePos();
	Vec2f px     = cursor - app.viewport_origin;
	px /= app.viewport_image_scale;


	ImGui::Begin("Viewport");
	bool is_viewport_focused = ImGui::IsWindowFocused();
	ImGui::End();
	if (!is_viewport_focused) return;

	glm::vec4 value;
	if (px.x >= 0 && px.y >= 0 && px.x < img.width && px.y < img.height) {
		ImGui::BeginTooltip();
		switch (imgNode.format) {
		case vk::Format::eR16G16B16A16Sfloat: {
			uint64_t value_;
			downloadImage(
			    renderer, img, &value_, glm::ivec2(px.x, px.y), glm::ivec2(1));

			value = glm::unpackHalf4x16(value_);
			break;
		}

		case vk::Format::eR32G32B32A32Sfloat: {
			downloadImage(
			    renderer, img, &value, glm::ivec2(px.x, px.y), glm::ivec2(1));
			break;
		}
		case vk::Format::eR32G32B32Sfloat: {
			glm::vec3 value_;
			downloadImage(
			    renderer, img, &value_, glm::ivec2(px.x, px.y), glm::ivec2(1));
			value = glm::vec4(value_, 0);
			break;
		}
		case vk::Format::eR8G8B8A8Unorm: {
			glm::tvec3<uint8_t> value_;
			downloadImage(
			    renderer, img, &value_, glm::ivec2(px.x, px.y), glm::ivec2(1));
			value = glm::vec4(value_, 0);
			break;
		}
		case vk::Format::eR8Unorm: {
			uint8_t value_;
			downloadImage(
			    renderer, img, &value_, glm::ivec2(px.x, px.y), glm::ivec2(1));
			value = glm::vec4(value_, 0, 0, 0);
			break;
		}
		case vk::Format::eR16Uint: { 
			uint16_t value_;
			downloadImage(
			    renderer, img, &value_, glm::ivec2(px.x, px.y), glm::ivec2(1));
			value = glm::vec4(value_, 0, 0, 0);
			break;
		}
		case vk::Format::eR16Sfloat: { 
			uint16_t value_;
			downloadImage(
			    renderer, img, &value_, glm::ivec2(px.x, px.y), glm::ivec2(1));
			value = glm::vec4(glm::unpackHalf1x16(value_), 0, 0, 0);
			break;
		}
		case vk::Format::eR32Sfloat: {
			float value_;
			downloadImage(
			    renderer, img, &value_, glm::ivec2(px.x, px.y), glm::ivec2(1));
			value = glm::vec4(value_, 0, 0, 0);
			break;
		}
		case vk::Format::eD32Sfloat: { 
			float value_;
			downloadImage(
			    renderer, img, &value_, glm::ivec2(px.x, px.y), glm::ivec2(1));
			value = glm::vec4(value_, 0, 0, 0);
			break;
		}
		case vk::Format::eR32G32Sfloat: { 
			glm::vec2 value_;
			downloadImage(
			    renderer, img, &value_, glm::ivec2(px.x, px.y), glm::ivec2(1));
			value = glm::vec4(value_, 0, 0);
			break;
		}
		case vk::Format::eR8G8Snorm: { 
			int8_t value_[2];
			downloadImage(
			    renderer, img, value_, glm::ivec2(px.x, px.y), glm::ivec2(1));
			value = glm::vec4(value_[0], value_[1], 0, 0);
			break;
		}
		case vk::Format::eR16G16Sfloat: { 
			uint32_t value_;
			downloadImage(
			    renderer, img, &value_, glm::ivec2(px.x, px.y), glm::ivec2(1));
			value = glm::vec4(glm::unpackHalf2x16(value_), 0, 0);
			break;
		}
		default: assert(false); break;
		}
		ImGui::Text(
			"Selected Image: %s, pixel pos: (%f, %f) Value: (%f, %f, %f, %f)",
			imgNode.name.begin(),
			px.x, px.y,
			value.x, value.y, value.z, value.w);
		ImGui::EndTooltip();
	}
}
}
