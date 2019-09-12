#include "rendergraph_parser.h"

#ifndef PI
#define PI 3.14159265358979323846f
#endif

#include <vector>

#include <thread>
#include <chrono>

#include <vulkan/vulkan.hpp>
#include <GLFW/glfw3.h>

#include "glm_include.h"
#include <glm/gtc/matrix_transform.hpp>

#include <fmt/format.h>

#include "debug_helper.h"

#include "renderer.h"
#include "rendergraph_parser.h"

#include "imgui.h"
#include "imgui_impl_glfw.h"

std::vector<vk::LayerProperties> getLayers()
{
	std::vector<vk::LayerProperties> layers =
	    vk::enumerateInstanceLayerProperties();

	return layers;
}

GLFWwindow* createWindow(Device &ctx)
{
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	GLFWwindow *window =
	    glfwCreateWindow(640, 480, "vkrenderer", NULL, NULL);

	if (!window) {
		throw std::runtime_error("ERROR: Could not create GLFW Window");
	}

	VkResult err = glfwCreateWindowSurface(
	    *ctx.instance,
	    window,
	    nullptr,
	    reinterpret_cast<VkSurfaceKHR *>(&(ctx.surface)));

	if (err) {
		throw std::runtime_error("ERROR: Could not create Vulkan Surface on GLFW Window");
		return nullptr;
	}

	return window;
}

struct Camera
{
	glm::mat4 model;
	glm::vec3 vel{0};
} cam;

struct MouseState {
	bool pressed{false};
	bool captured{false};
	glm::vec2 pos;
} mouseState;

struct KeyState {
	bool pressed[GLFW_KEY_LAST];
} keyState;

struct InputState {
	MouseState mouse;
	KeyState keyboard;
} state;

void mouseClicked(GLFWwindow *window)
{
	state.mouse.pressed = false;
	// state.mouse.captured = true;
	// glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

void mousePressCallback(GLFWwindow *window, int button, int action, int mods)
{
	if (action == GLFW_PRESS) {
		state.mouse.pressed = true;
	}

	if (action == GLFW_RELEASE) {
		mouseClicked(window);
	}
}

void keyboardCallback(
    GLFWwindow *window, int key, int scancode, int action, int mods)
{
	if (action == GLFW_PRESS) {
		state.keyboard.pressed[key] = true;
	}

	if (action == GLFW_RELEASE) {
		state.keyboard.pressed[key] = false;

		if (key == GLFW_KEY_ESCAPE) {
			state.mouse.captured = false;
			glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
		}
	}
}

glm::mat3 yawCamera(float value)
{
	auto axis = glm::vec3(0, 1, 0);

	glm::mat3 rotation =
	    glm::mat3(glm::rotate(glm::mat4(1), value * PI * -2.f, axis));

	return rotation;
}

glm::mat3 pitchCamera(float value)
{
	auto axis = cam.model[0].xyz();

	glm::mat3 rotation =
	    glm::mat3(glm::rotate(glm::mat4(1), value * PI * -1.f, axis));

	return rotation;
}

void updateCamera(GLFWwindow *window, float delta, float sensitivity = 0.2f)
{
	glm::dvec2 pos;
	glfwGetCursorPos(window, &pos.x, &pos.y);
	glm::vec2 newpos(pos);

	glm::mat3 rotation(cam.model);
	glm::vec4 translation = cam.model[3];

	if (state.mouse.captured) {
		glm::ivec2 size;
		glfwGetWindowSize(window, &size.x, &size.y);

		glm::vec2 dist = newpos - state.mouse.pos;
		dist /= glm::vec2(size);
		dist *= sensitivity;

		auto yaw   = yawCamera(dist.x);
		auto pitch = pitchCamera(dist.y);
		cam.model  = yaw * pitch * rotation;
	}

	glm::vec3 x = rotation[0];
	glm::vec3 y = rotation[1];
	glm::vec3 z = rotation[2];
	float     speed{100.f};
	x *= speed * delta;
	y *= speed * delta;
	z *= speed * delta;

	bool key_pressed = false;
	if (state.keyboard.pressed[GLFW_KEY_W]) {
		cam.vel -= z;
		key_pressed = true;
	}
	if (state.keyboard.pressed[GLFW_KEY_S]) {
		cam.vel += z;
		key_pressed = true;
	}
	if (state.keyboard.pressed[GLFW_KEY_A]) {
		cam.vel -= x;
		key_pressed = true;
	}
	if (state.keyboard.pressed[GLFW_KEY_D]) {
		cam.vel += x;
		key_pressed = true;
	}
	if (state.keyboard.pressed[GLFW_KEY_Q]) {
		cam.vel -= y;
		key_pressed = true;
	}
	if (state.keyboard.pressed[GLFW_KEY_E]) {
		cam.vel += y;
		key_pressed = true;
	}

	if (glm::length(cam.vel) > 10.f) cam.vel = glm::normalize(cam.vel) * 10.f;

	translation += glm::vec4(cam.vel * delta, 0);
	if (!key_pressed) cam.vel *= 0.95f;

	if (glm::length(cam.vel) < 0.000001f) cam.vel = glm::vec3(0);
	cam.model[3] = translation;

	state.mouse.pos = newpos;
}

void initKeyState()
{
	for (int i = 0; i < GLFW_KEY_LAST; ++i) {
		state.keyboard.pressed[i] = false;
	}
}

void updateUniformBuffers(RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          uint32_t            idx)
{
	const auto &device = renderer.ctx;
	UniformBufferObject ubo = {};

	// convert LH to RH system
	ubo.model = glm::mat4(1);
	// ubo.model[0].x *= -1;
	ubo.view = glm::inverse(cam.model);
	ubo.proj =
	    glm::perspective(glm::radians(45.f),
	                     device.swapchain.width / float(device.swapchain.height),
	                     0.1f,
	                     100.f);

	ubo.proj[1][1] *= -1.f;

	{
		auto device = *renderer.ctx.dev;

		BufferMapper mapper(device, graph.uniformBufferNodes[0].buffers[idx]);
		std::memcpy(mapper.data, &ubo, sizeof(ubo));
	}
}

void drawGUI(RenderGraph::Graph &graph)
{
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();
	ImGui::Begin("GUI");
	auto &deferred_renderer = graph.getImageNode("gbuffer_albedo");
	ImGui::Image(deferred_renderer.views[0], ImVec2(512, 512));
	ImGui::End();
	ImGui::EndFrame();
}

template<typename T>
class Deferred
{
public:
	explicit Deferred(T act) : act_(act) {}
	~Deferred() { act_(); }

private:
	T act_;
};

void renderImGui(RenderGraph::Graph &graph, Renderer &renderer, uint32_t i)
{
	auto &renderPassNode = graph.getRenderPassNode("imgui");
	auto &pass = renderer.passes[renderPassNode.renderPassIdx];
	auto &pipelineNode = graph.getPipelineNode("imgui");
	auto &pipeline = renderer.pipelines[pipelineNode.idx];

	auto cmd = renderPassNode.beginSubCommandBuffer(&graph, &renderer, i);
	Deferred destroy_cmd([&cmd](){ cmd.end(); });

	ImGui::Render();
	auto *draw_data = ImGui::GetDrawData();
	assert(draw_data);

    // Avoid rendering when minimized, scale coordinates for retina displays (screen coordinates != framebuffer coordinates)
    int fb_width = (int)(draw_data->DisplaySize.x * draw_data->FramebufferScale.x);
    int fb_height = (int)(draw_data->DisplaySize.y * draw_data->FramebufferScale.y);
    if (fb_width <= 0 || fb_height <= 0 || draw_data->TotalVtxCount == 0)
        return;

    // Create or resize the vertex/index buffers
    size_t vertex_size = draw_data->TotalVtxCount * sizeof(ImDrawVert);
    size_t index_size = draw_data->TotalIdxCount * sizeof(ImDrawIdx);

	auto &imguiAssetNode = graph.getAssetNode("imgui");
	auto &posNode        = graph.getVertexAttributeNode("vertex");

	if (posNode.buffer.buffer.size < vertex_size)
		posNode.buffer = VertexBuffer(
		    renderer.ctx.allocator, vertex_size, HostVisible::flags);

	if (imguiAssetNode.indexBuffer.buffer.size < index_size)
		imguiAssetNode.indexBuffer =
		    IndexBuffer(renderer.ctx.allocator, index_size, HostVisible::flags);

	// Upload vertex/index data into a single contiguous GPU buffer
    {
		BufferMapper vertMapper(*renderer.ctx.dev, posNode.buffer);
		BufferMapper idxMapper(*renderer.ctx.dev, imguiAssetNode.indexBuffer);
        ImDrawVert* vtx_dst = (ImDrawVert*)vertMapper.data;
        ImDrawIdx* idx_dst = (ImDrawIdx*)idxMapper.data;
        for (int n = 0; n < draw_data->CmdListsCount; n++)
        {
            const ImDrawList* cmd_list = draw_data->CmdLists[n];
            memcpy(vertMapper.data, cmd_list->VtxBuffer.Data, cmd_list->VtxBuffer.Size * sizeof(ImDrawVert));
            memcpy(idxMapper.data, cmd_list->IdxBuffer.Data, cmd_list->IdxBuffer.Size * sizeof(ImDrawIdx));
            vtx_dst += cmd_list->VtxBuffer.Size;
            idx_dst += cmd_list->IdxBuffer.Size;
        }
    }

    // Will project scissor/clipping rectangles into framebuffer space
    ImVec2 clip_off = draw_data->DisplayPos;         // (0,0) unless using multi-viewports
    ImVec2 clip_scale = draw_data->FramebufferScale; // (1,1) unless using retina display which are often (2,2)

    // Render command lists
    // (Because we merged all buffers into a single one, we maintain our own offset into them)
    int global_vtx_offset = 0;
    int global_idx_offset = 0;

	float scale[2];
	scale[0] = 2.0f / draw_data->DisplaySize.x;
	scale[1] = 2.0f / draw_data->DisplaySize.y;
	float translate[2];
	translate[0] = -1.0f - draw_data->DisplayPos.x * scale[0];
	translate[1] = -1.0f - draw_data->DisplayPos.y * scale[1];
	cmd.pushConstants(*pipeline.pipelineLayout,
	                  vk::ShaderStageFlagBits::eAllGraphics,
	                  sizeof(float) * 0,
	                  sizeof(float) * 2,
	                  scale);
	cmd.pushConstants(*pipeline.pipelineLayout,
	                  vk::ShaderStageFlagBits::eAllGraphics,
	                  sizeof(float) * 2,
	                  sizeof(float) * 2,
	                  translate);

	pipeline.bind(cmd, fb_width, fb_height);
	pipelineNode.bindData(&graph, &renderer, imguiAssetNode, i, cmd);

	for (int n = 0; n < draw_data->CmdListsCount; n++) {
		const ImDrawList *cmd_list = draw_data->CmdLists[n];
		for (int cmd_i = 0; cmd_i < cmd_list->CmdBuffer.Size; cmd_i++) {
			const ImDrawCmd *pcmd = &cmd_list->CmdBuffer[cmd_i];
			// Project scissor/clipping rectangles into framebuffer space
			ImVec4 clip_rect;
			clip_rect.x = (pcmd->ClipRect.x - clip_off.x) * clip_scale.x;
			clip_rect.y = (pcmd->ClipRect.y - clip_off.y) * clip_scale.y;
			clip_rect.z = (pcmd->ClipRect.z - clip_off.x) * clip_scale.x;
			clip_rect.w = (pcmd->ClipRect.w - clip_off.y) * clip_scale.y;

			if (clip_rect.x < fb_width && clip_rect.y < fb_height &&
			    clip_rect.z >= 0.0f && clip_rect.w >= 0.0f) {
				// Negative offsets are illegal for vkCmdSetScissor
				if (clip_rect.x < 0.0f) clip_rect.x = 0.0f;
				if (clip_rect.y < 0.0f) clip_rect.y = 0.0f;

				// Apply scissor/clipping rectangle
				vk::Rect2D scissor;
				scissor
				    .setOffset({(int32_t)(clip_rect.x), (int32_t)(clip_rect.y)})
				    .setExtent({(uint32_t)(clip_rect.z - clip_rect.x),
				                (uint32_t)(clip_rect.w - clip_rect.y)});
				cmd.setScissor(0, 1, &scissor);

				// Draw
				cmd.drawIndexed(pcmd->ElemCount,
				                1,
				                pcmd->IdxOffset + global_idx_offset,
				                pcmd->VtxOffset + global_vtx_offset,
				                0);
			}
		}
		global_idx_offset += cmd_list->IdxBuffer.Size;
		global_vtx_offset += cmd_list->VtxBuffer.Size;
	}
	renderPassNode.fillCommandBuffer(&graph, &renderer, i);
}

void mainLoop(GLFWwindow *window, RenderGraph::Graph &graph, Renderer &renderer)
{
	using namespace std::chrono_literals;
	using clock = std::chrono::high_resolution_clock;
	float delta{0};
	cam.vel = glm::vec3(0);
	auto start = clock::now();
	initKeyState();
	while (!glfwWindowShouldClose(window)) {
		/* Poll for and process events */
		glfwPollEvents();
		updateCamera(window, delta);
		auto idx = renderer.ctx.prepareDraw();
		updateUniformBuffers(graph, renderer, idx);
		drawGUI(graph);
		renderImGui(graph, renderer, idx);
		renderer.draw(idx);
		auto end = clock::now();
		delta    = std::chrono::nanoseconds(end - start).count() /
		        float(std::nano::den);
		start = end;
	}

}

void initImGui(GLFWwindow *window, RenderGraph::Graph &graph, Renderer &renderer)
{
    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;       // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;           // Enable Docking

    // Setup Dear ImGui style
    ImGui::StyleColorsDark();

	// When viewports are enabled we tweak WindowRounding/WindowBg so platform
	// windows can look identical to regular ones.
	ImGuiStyle &style = ImGui::GetStyle();
	if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
    {
        style.WindowRounding = 0.0f;
        style.Colors[ImGuiCol_WindowBg].w = 1.0f;
    }

	// Setup Platform/Renderer bindings
	// Setup back-end capabilities flags
	io.BackendRendererName = "imgui_impl_vulkan";
	io.BackendFlags |=
	    ImGuiBackendFlags_RendererHasVtxOffset;  // We can honor the
	                                             // ImDrawCmd::VtxOffset field,
	                                             // allowing for large meshes.
	io.BackendFlags |=
	    ImGuiBackendFlags_RendererHasViewports;  // We can create
	                                             // multi-viewports on the
	                                             // Renderer side (optional)

	// Upload Fonts
	unsigned char* pixels;
    int width, height;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

	Texture tx(width, height, VK_FORMAT_R8G8B8A8_UNORM);
	std::memcpy(tx.data(), pixels, tx.size());
	auto &imguiAssetNode = graph.getAssetNode("imgui");
	auto &fontImageNode = graph.getImageNode("imguifonts");

	graph.imageStore.emplace_back(
	    renderer.ctx.allocator,
	    *renderer.ctx.dev,
	    width,
	    height,
	    1,
	    fontImageNode.format,
	    vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferDst,
	    vk::ImageAspectFlagBits::eColor);

	renderer.ctx.setColorImageLayoutTransition(
	    graph.imageStore.back().image,
	    1,
	    vk::ImageLayout::eUndefined,
	    vk::ImageLayout::eShaderReadOnlyOptimal);

	fontImageNode.views.push_back(graph.imageStore.back().view);
	fontImageNode.views.push_back(graph.imageStore.back().view);

	io.Fonts->TexID =
	    (ImTextureID)(intptr_t)VkImage(graph.imageStore.back().image);
	imguiAssetNode.uploadTexture(&renderer, tx, graph.imageStore.back());

	auto &posNode = graph.getVertexAttributeNode("vertex");

	posNode.buffer = VertexBuffer(
		renderer.ctx.allocator, 256 * sizeof(ImDrawVert), HostVisible::flags);
	imguiAssetNode.indexBuffer =
		IndexBuffer(renderer.ctx.allocator, 256 * sizeof(ImDrawIdx), HostVisible::flags);

	auto &renderPassNode = graph.getRenderPassNode("imgui");

	renderPassNode.customDraw = [&graph, &renderPassNode](Renderer *,
	                                                      uint32_t) {};
	ImGui_ImplGlfw_InitForVulkan(window, true);
}

void uploadScene(RenderGraph::Graph &graph,
                 Renderer &          renderer,
                 const std::string & scene)
{
	auto &assetNode = graph.getAssetNode("scene");
	if (!scene.empty()) assetNode.objects = geometryloader::load(scene);

	auto &posNode    = graph.getVertexAttributeNode("position");
	auto &normalNode = graph.getVertexAttributeNode("normal");
	auto &uvNode     = graph.getVertexAttributeNode("uv");

	posNode.size = sizeof(glm::vec3) *
	               assetNode.objects.meshData.perVertex.positions.size();
	normalNode.size =
	    sizeof(glm::vec3) * assetNode.objects.meshData.perVertex.normals.size();
	uvNode.size =
	    sizeof(glm::vec2) * assetNode.objects.meshData.perVertex.uvs.size();

	assetNode.createGeometryBuffers(&graph, &renderer);

	RenderGraph::AssetNode::uploadData(
	    &renderer,
	    assetNode.objects.meshData.perVertex.positions,
	    posNode.buffer);

	RenderGraph::AssetNode::uploadData(
	    &renderer,
	    assetNode.objects.meshData.perVertex.normals,
	    normalNode.buffer);

	RenderGraph::AssetNode::uploadData(
	    &renderer, assetNode.objects.meshData.perVertex.uvs, uvNode.buffer);
}

int main(int argc, char **argv)
{
	if (!glfwInit()) {
		throw std::runtime_error("ERROR: Could not initialize GLFW");
	}

	if (!glfwVulkanSupported()) {
		throw std::runtime_error("ERROR: GLFW does not support Vulkan");
	}

	cam.model = glm::inverse(glm::lookAt(glm::vec3(1, 2.0, -7), glm::vec3(0), glm::vec3(0, 1, 0)));

	std::string scene = argv[1];

	{
		Renderer renderer;
		auto *window = createWindow(renderer.ctx);
		renderer.init();
		auto width  = renderer.ctx.swapchain.width;
		auto height = renderer.ctx.swapchain.height;

		{
			RenderGraph::Graph graph = load_graph("../rendergraphs/basic_deferred.rg", width, height);
			uploadScene(graph, renderer, scene);
			initImGui(window, graph, renderer);
			graph.configureRenderer(&renderer);
			glfwSetMouseButtonCallback(window, mousePressCallback);
			glfwSetKeyCallback(window, keyboardCallback);
			mainLoop(window, graph, renderer);
		}
	}
	glfwTerminate();
	return 0;
}
