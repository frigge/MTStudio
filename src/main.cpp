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

#include <tinyformat/tinyformat.h>

#include "debug_helper.h"

#include "renderer.h"
#include "rendergraph_parser.h"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_vulkan.h"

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
	state.mouse.captured = true;
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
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

    // When viewports are enabled we tweak WindowRounding/WindowBg so platform windows can look identical to regular ones.
    ImGuiStyle& style = ImGui::GetStyle();
    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
    {
        style.WindowRounding = 0.0f;
        style.Colors[ImGuiCol_WindowBg].w = 1.0f;
    }

	// Setup Platform/Renderer bindings
    // ImGui_ImplGlfw_InitForVulkan(window, true);

    // Upload Fonts
    unsigned char* pixels;
    int width, height;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

	Texture tx(width, height, VK_FORMAT_R8G8B8A8_UNORM);
	std::memcpy(tx.data(), pixels, tx.size());
	auto &imguiAssetNode = graph.getAssetNode("imgui");
	auto &fontImageNode = graph.getImageNode("imguifonts");
	fontImageNode.createImage(&graph, &renderer, width, height);
	imguiAssetNode.uploadTexture(&renderer, tx, graph.imageStore[fontImageNode.idx]);
}

void drawImGui(RenderGraph::Graph &graph)
{
    ImGuiViewport* main_viewport = ImGui::GetMainViewport();
	auto &imguiAssetNode = graph.getAssetNode("imgui");

	auto *draw_data = main_viewport->DrawData;
}

void uploadScene(RenderGraph::Graph &graph,
                 Renderer &          renderer,
                 const std::string & scene)
{
	auto &assetNode = graph.getAssetNode("scene");
	if (!scene.empty())
		assetNode.objects = geometryloader::load(scene);

	RenderGraph::AssetNode::uploadGeometry(
	    &renderer, assetNode.mesh, assetNode.objects);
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
