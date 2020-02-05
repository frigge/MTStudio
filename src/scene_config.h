#include "rendergraph.h"

#define IM_VEC2_CLASS_EXTRA    \
	ImVec2(const glm::vec2 &f) \
	{                          \
		x = f.x;               \
		y = f.y;               \
	}                          \
	operator glm::vec2() const { return glm::vec2(x, y); }

#include "imgui.h"

#include <string>
#include <GLFW/glfw3.h>

#ifndef PI
#define PI 3.14159265358979323846f
#endif

struct Camera
{
	glm::mat4 model{1};
	glm::vec3 vel{0};
	float     fov{45.f};
};

struct MouseState {
	glm::vec2 pos;
	bool pressed{false};
	bool captured{false};
	bool moved;
};

struct KeyState {
	bool pressed[GLFW_KEY_LAST + 1];
};

struct InputState {
	MouseState mouse;
	KeyState keyboard;
};

struct GuiCallback
{
	std::function<bool()> cb;
	enum CallbackType {
		VIEWPORT,
		PROPERTIES,
		CUSTOM
	} type;
};

struct App
{
	std::vector<
	    std::function<void(RenderGraph::Graph &, Renderer &, uint32_t, float)>>
	                         update_callbacks;
	std::vector<GuiCallback> gui_callbacks;

	ImGuiID dockspace_id;

	bool initialized{false};

	InputState state;
	Camera     cam;
};

extern App app;

template<typename T>
std::vector<T> downloadImage(const Renderer &renderer, Image &img)
{
	uint8_t channels = 4;
	// switch (img.format) {
	// case vk::Format::eR32G32B32A32Sfloat:
	// case vk::Format::eR8G8B8A8Uint:
	// 	channels = 4;
	// case vk::Format::eR32G32B32Sfloat:
	// case vk::Format::eR8G8B8Uint:
	// 	channels = 3;
	// default:
	// 	throw std::runtime_error("Unsupported Image format");
	// }

	size_t size =  img.width * img.height * img.depth * channels;
	std::vector<T> ret(size);
	Buffer stagingBuffer(VmaVulkanAllocator{renderer.ctx.vma_allocator},
	                     ret.size() * sizeof(T),
	                     vk::BufferUsageFlagBits::eTransferDst,
	                     Buffer::host_visible_flags);

	{
		OneShotCommandBuffer cmd{*renderer.ctx.dev,
								 *renderer.ctx.commandPool,
								 renderer.ctx.graphicsQueue};
		auto prev_layout = img.layout;
		img.setLayout(cmd.cmd, vk::ImageLayout::eTransferSrcOptimal);

		vk::BufferImageCopy copyRegion;
		copyRegion.setBufferOffset(0)
		    .setImageExtent({img.width, img.height, 1})
		    .imageSubresource.setAspectMask(vk::ImageAspectFlagBits::eColor)
		    .setLayerCount(1);

		cmd.cmd.copyImageToBuffer(
		    img.image, img.layout, stagingBuffer.ref.vkbuffer, {copyRegion});

		img.setLayout(cmd.cmd, prev_layout);
	}
	{
		BufferMapper mapper(*renderer.ctx.dev, stagingBuffer);
		std::memcpy(ret.data(), mapper.data, stagingBuffer.info.size);
	}

	return ret;
}

void loadScene(RenderGraph::Graph &       graph,
               Renderer &                 renderer,
               RenderGraph::PipelineNode *pipelineNode,
               const std::string &        scene);

void updateCameraBuffer(RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const char *        mvpBufferNodeName,
                        const Camera &      cam,
                        uint32_t            idx);
