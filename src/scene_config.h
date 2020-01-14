#include "rendergraph.h"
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

extern Camera cam;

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

extern InputState state;

template<typename T>
std::vector<T> downloadImage(const Renderer &renderer, Image &img)
{
	size_t size =  img.width * img.height * img.depth * 4;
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
