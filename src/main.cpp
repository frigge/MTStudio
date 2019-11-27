#include "rendergraph_parser.h"

#ifndef PI
#define PI 3.14159265358979323846f
#endif

#include <vector>

#include <chrono>
#include <thread>

#include <GLFW/glfw3.h>
#include <vulkan/vulkan.hpp>

#include <glm/gtc/matrix_transform.hpp>
#include "glm_include.h"

#include <fmt/format.h>

#include "debug_helper.h"

#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_vkrenderer.h"
#include "renderer.h"
#include "rendergraph_parser.h"
#include "scene_config_parser.h"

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

std::vector<std::function<void(RenderGraph::Graph&, Renderer&, uint32_t, float)>> update_callbacks;
std::vector<std::function<void()>> gui_callbacks;

void update(RenderGraph::Graph &graph, Renderer &renderer, uint32_t idx, float delta)
{
	for (auto fn : update_callbacks) {
		fn(graph, renderer, idx, delta);
	}
}

ImGuiID dockspace_id;

void initDockLayout()
{
	ImGui::DockBuilderRemoveNode(dockspace_id);
	ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
	ImGui::DockBuilderSetNodeSize(dockspace_id,
									ImGui::GetCurrentWindow()->Size);
	ImGuiID dock_main_id = dockspace_id;
	ImGuiID dock_id_prob = ImGui::DockBuilderSplitNode(
		dock_main_id, ImGuiDir_Right, 0.2f, NULL, &dock_main_id);
	ImGui::DockBuilderDockWindow("Viewport", dock_main_id);
	ImGui::DockBuilderDockWindow("Properties", dock_id_prob);
}

bool initialized{false};
bool drawMainWindow()
{
	auto viewport = ImGui::GetMainViewport();
	ImGui::SetNextWindowPos(viewport->Pos);
	ImGui::SetNextWindowSize(viewport->Size);
	ImGui::SetNextWindowViewport(viewport->ID);

	bool open{true};
	ImGuiWindowFlags flags = 0;
	// flags |= ImGuiWindowFlags_NoResize;
	flags |= ImGuiWindowFlags_MenuBar;
	flags |= ImGuiWindowFlags_AlwaysAutoResize;
	flags |= ImGuiWindowFlags_NoMove;
	flags |= ImGuiWindowFlags_NoCollapse;
	flags |= ImGuiWindowFlags_NoNav;
	flags |= ImGuiWindowFlags_NoTitleBar;
	flags |= ImGuiWindowFlags_NoDocking;
	// flags |= ImGuiWindowFlags_ChildWindow;

	ImGui::Begin("Hello World", &open, flags);
	static ImGuiDockNodeFlags dockspace_flags = ImGuiDockNodeFlags_None;
	dockspace_id    = ImGui::GetID("MyDockSpace");
	ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), dockspace_flags);

	if (!initialized) {
		initialized = true;
		initDockLayout();
	}
	ImGui::DockBuilderFinish(dockspace_id);

	if (ImGui::BeginMenuBar()) {
		if (ImGui::BeginMenu("File")) {
			if (ImGui::MenuItem("Exit", "E", false, true)) {
				return false;
			}
			ImGui::EndMenu();
		}
		ImGui::EndMenuBar();
	}

	ImGui::End();
	return true;
}

intptr_t imageComboBox(RenderGraph::Graph &graph)
{
	Array<const char*> images;
	uint32_t i{0};
	int initialIdx = 0;
	for (const auto &desc : graph.descriptorSetNodes) {
		if (StringView(desc.name.c_str()).contains("output")) {
			if (desc.name == "imgui/output") initialIdx = i;
			images.add(desc.name.c_str());
			++i;
		}
	}

	static int descIdx = initialIdx;

	ImGui::Combo("Output Image", &descIdx, images.begin(), images.size());

	return graph.getDescriptorSetNode(images[descIdx]).idx;
}
	
void drawGUI(RenderGraph::Graph &graph, GLFWwindow *window)
{
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();
	drawMainWindow();
	ImGui::Begin("Viewport");
	intptr_t descriptorSetIdx = imageComboBox(graph);
	if (ImGui::ImageButton((ImTextureID)descriptorSetIdx, ImGui::GetWindowSize()))
		mouseClicked(window);
	ImGui::End();
	ImGui::Begin("Properties");
	for (auto fn : gui_callbacks) { fn(); }
	ImGui::End();
	ImGui::EndFrame();
}

void imgui_update(GLFWwindow *        window,
                  RenderGraph::Graph &graph,
                  Renderer &          renderer,
                  uint32_t            idx)
{
	if (graph.renderPassNodeMap.contains("imgui/imgui")) {
		drawGUI(graph, window);
		renderImGui(graph, renderer, idx);
	}
}

void init_simple_deferred(GLFWwindow *        window,
                          RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          const SceneConfig & cfg)
{
	loadScene(graph,
	          renderer,
	          &graph.getPipelineNode("gbuffer/pipeline"),
	          cfg.geometry_file);
}

namespace
{
bool sphere_computed{false};
}  // namespace

void init_simple_raymarcher(GLFWwindow *        window,
                            RenderGraph::Graph &graph,
                            Renderer &          renderer,
                            const SceneConfig & cfg)
{
	loadScene(
	    graph,
	    renderer,
	    &graph.getPipelineNode("volume_visualization"),
	    cfg.geometry_file);

	auto &volumeImageNode = graph.getImageNode("volume");
	auto &spherePipelineNode =
		graph.getPipelineNode("sphere_volume/sphere");
	spherePipelineNode.compute_threads =
	    volumeImageNode.width * volumeImageNode.height * volumeImageNode.depth;

	Array<uint32_t> computeQueue;
	graph.createRenderQueue(computeQueue, "sphere_volume/sphere");
	update_callbacks.push_back(
	    [computeQueue](RenderGraph::Graph &graph,
	                   Renderer &          renderer,
	                   uint32_t            idx,
	                   float) {
		    if (!sphere_computed) {
			    // create sphere volume

			    {
				    OneShotCommandBuffer cmd{*renderer.ctx.dev,
				                             *renderer.ctx.commandPool,
				                             renderer.ctx.graphicsQueue};

				    for (auto &passIdx : computeQueue) {
					    auto &pass = renderer.passes[passIdx];
					    pass.beginRenderPass(cmd.cmd, 0);
					    cmd.cmd.executeCommands(*pass.commandBuffers[0]);
					    pass.endRenderPass(cmd.cmd);
				    }
			    }
			    sphere_computed = true;
		    }
	    });
}

namespace
{
struct Light
{
	glm::vec4 direction{1};
	glm::vec4 color{1};
};

struct EikonalRendererSettings
{
	Light      light;
	glm::ivec2 patch_cnt{16, 16};
	float      stepsize{.1};
} eikonal_settings;

struct LightView
{
	glm::mat4 view;
} light_view;
}  // namespace

void init_eikonal_wavefront_buffers(RenderGraph::Graph &graph, Renderer &renderer)
{
	auto &patchPosBufferNode = graph.getBufferNode("wavefront_vis/wavefront");
	patchPosBufferNode.size  = sizeof(glm::vec3) * 4 *
	                          eikonal_settings.patch_cnt.x *
	                          eikonal_settings.patch_cnt.y;
	patchPosBufferNode.createBuffer(&renderer);

	auto &patchNormalBufferNode = graph.getBufferNode("wavefront_vis/normals");
	patchNormalBufferNode.size  = sizeof(glm::vec3) * 4 *
	                             eikonal_settings.patch_cnt.x *
	                             eikonal_settings.patch_cnt.y;
	patchNormalBufferNode.createBuffer(&renderer);

	auto &patchColorBufferNode = graph.getBufferNode("wavefront_vis/colors");
	patchColorBufferNode.size  = sizeof(glm::vec3) * 4 *
	                             eikonal_settings.patch_cnt.x *
	                             eikonal_settings.patch_cnt.y;
	patchColorBufferNode.createBuffer(&renderer);

	auto &patchIndexBufferNode = graph.getBufferNode("wavefront_vis/indices");
	patchIndexBufferNode.size = sizeof(uint32_t) * 2 * 3 *
	                            eikonal_settings.patch_cnt.x *
	                            eikonal_settings.patch_cnt.y;
	patchIndexBufferNode.createBuffer(&renderer);

	auto &wavefrontPipeline = graph.getPipelineNode("wavefront_vis/init_wavefront");
	wavefrontPipeline.compute_threads =
	    eikonal_settings.patch_cnt.x * eikonal_settings.patch_cnt.y;

	auto &lightViewNode = graph.getBufferNode("light_view");
	lightViewNode.size = sizeof(light_view);
	lightViewNode.createBuffer(&renderer);

	eikonal_settings.light.direction =
	    glm::vec4(glm::normalize(glm::vec3(-1, -1, 0)), 0);

	light_view.view = glm::lookAt(
	    glm::vec3(0), glm::normalize(glm::vec3(-1, -1, 0)), glm::vec3(0, 1, 0));

	{
		BufferMapper mapper(*renderer.ctx.dev, lightViewNode.buffers[0]);
		std::memcpy(mapper.data, &light_view, sizeof(light_view));
	}

	auto &settingsNode = graph.getBufferNode("imgui/settings");
	settingsNode.size = sizeof(eikonal_settings);
	settingsNode.createBuffer(&renderer);

	{
		BufferMapper mapper(*renderer.ctx.dev, settingsNode.buffers[0]);
		std::memcpy(mapper.data, &eikonal_settings, sizeof(eikonal_settings));
	}
}

void step_eikonal_wavefront(RenderGraph::Graph &graph,
                            Renderer &          renderer,
                            uint32_t            idx)
{
	OneShotCommandBuffer cmd{*renderer.ctx.dev,
	                         *renderer.ctx.commandPool,
	                         renderer.ctx.graphicsQueue};
}

namespace
{
bool eikonal_initialized{false};
bool step_eikonal{false};
bool animate_eikonal_wavefront{false};
}  // namespace
void init_eikonal_renderer(GLFWwindow *        window,
                           RenderGraph::Graph &graph,
                           Renderer &          renderer,
                           const SceneConfig & cfg)
{
	loadScene(
	    graph,
	    renderer,
	    &graph.getPipelineNode("volume_visualization"),
	    cfg.geometry_file);

	init_eikonal_wavefront_buffers(graph, renderer);

	update_callbacks.push_back([](RenderGraph::Graph &graph,
	                              Renderer &          renderer,
	                              uint32_t            idx,
	                              float delta) {
		if (!eikonal_initialized) {
			OneShotCommandBuffer cmd{*renderer.ctx.dev,
			                         *renderer.ctx.commandPool,
			                         renderer.ctx.graphicsQueue};

			Array<uint32_t> queue;
			graph.createRenderQueue(queue, "wavefront_vis/init_wavefront");
			renderer.executeQueue(cmd.cmd, queue, idx);

			eikonal_initialized = true;
		}
		static float time{0};
		time += delta;
		static int last_step_time = 0;
		if (step_eikonal || (animate_eikonal_wavefront && (int(time) % 1) == 0 && int(time) != last_step_time)) {
			{
				last_step_time = int(time);
				OneShotCommandBuffer cmd{*renderer.ctx.dev,
										 *renderer.ctx.commandPool,
										 renderer.ctx.graphicsQueue};
				Array<uint32_t> queue;
				graph.createRenderQueue(queue, "wavefront_vis/step_wavefront");
				renderer.executeQueue(cmd.cmd, queue, idx);

				if (step_eikonal) step_eikonal = false;
			}
		}
	});
	gui_callbacks.push_back([]() {
		if (ImGui::Button("reset wavefront")) { eikonal_initialized = false; }
		if (ImGui::Button("step wavefront")) { step_eikonal = true; }
		ImGui::Checkbox("animate wavefront", &animate_eikonal_wavefront);
	});
}

void init_rt_gbuffer(GLFWwindow *        window,
                     RenderGraph::Graph &graph,
                     Renderer &          renderer,
                     const SceneConfig & cfg)
{
	loadScene(graph,
	          renderer,
	          &graph.getPipelineNode("rt_gbuffer/rt_gbuffer"),
	          cfg.geometry_file);
}

namespace
{
struct RtShadowSettings
{
	glm::vec4 direction{-1, -1, 0, 0};
	glm::vec4 color{1};
} rt_shadow_settings;
}  // namespace

void init_rt_deferred_shadows(GLFWwindow *        window,
                              RenderGraph::Graph &graph,
                              Renderer &          renderer,
                              const SceneConfig & cfg)
{
	auto &settingsNode = graph.getBufferNode("imgui/settings");
	settingsNode.size += sizeof(rt_shadow_settings);

	gui_callbacks.push_back([]() {
		ImGui::DragFloat3("direction",
		                  (float *)&rt_shadow_settings.direction,
		                  0.01f,
		                  -1.f,
		                  1.f);
		rt_shadow_settings.direction =
		    glm::vec4(glm::normalize(rt_shadow_settings.direction.xyz()), 0);
		ImGui::ColorEdit3("color", (float *)&rt_shadow_settings.color);
	});

	update_callbacks.push_back(
	    [](RenderGraph::Graph &graph, Renderer &renderer, uint32_t idx, float) {
		    auto &       settingsNode = graph.getBufferNode("imgui/settings");
		    BufferMapper mapper(*renderer.ctx.dev, settingsNode.buffers[idx]);
		    std::memcpy(
		        mapper.data, &rt_shadow_settings, sizeof(rt_shadow_settings));
	    });

	loadScene(graph,
	          renderer,
	          &graph.getPipelineNode("gbuffer/pipeline"),
	          cfg.geometry_file);
}

void custom_init(GLFWwindow *        window,
                 RenderGraph::Graph &graph,
                 Renderer &          renderer,
                 const SceneConfig & cfg)
{
	if (cfg.name == "rt_deferred_shadows") {
		init_rt_deferred_shadows(window, graph, renderer, cfg);
	}
	else if (cfg.name == "rt_gbuffer") {
		init_rt_gbuffer(window, graph, renderer, cfg);
	}
	else if (cfg.name == "simple_deferred") {
		init_simple_deferred(window, graph, renderer, cfg);
	}
	else if (cfg.name == "simple_raymarcher") {
		init_simple_raymarcher(window, graph, renderer, cfg);
	}
	else if (cfg.name == "eikonal_renderer") {
		init_eikonal_renderer(window, graph, renderer, cfg);
	}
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

struct UniformBufferObject
{
	glm::mat4 model;
	glm::mat4 view;
	glm::mat4 proj;
};

struct Camera
{
	glm::mat4 model;
	glm::vec3 vel{0};
} cam;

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
		auto &uboNode = graph.getBufferNode("scene_geometry/mvp");
		auto device = *renderer.ctx.dev;
		BufferMapper mapper(device, uboNode.buffers[idx]);
		std::memcpy(mapper.data, &ubo, sizeof(ubo));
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

	if (!key_pressed) cam.vel *= 0.95f;

	if (glm::length(cam.vel) > 10.f) cam.vel = glm::normalize(cam.vel) * 10.f;

	translation += glm::vec4(cam.vel * delta, 0);

	if (glm::length(cam.vel) < 0.001f) cam.vel = glm::vec3(0);
	cam.model[3] = translation;

	state.mouse.pos = newpos;
}

void initKeyState()
{
	for (int i = 0; i < GLFW_KEY_LAST; ++i) {
		state.keyboard.pressed[i] = false;
	}
}

GLFWwindow* createWindow(Device &ctx, std::string name)
{
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	GLFWwindow *window =
	    glfwCreateWindow(640, 480, name.c_str(), NULL, NULL);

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
		update(graph, renderer, idx, delta);
		imgui_update(window, graph, renderer, idx);
		renderer.draw(idx);
		auto end = clock::now();
		delta    = std::chrono::nanoseconds(end - start).count() /
		        float(std::nano::den);
		start = end;
	}
}

int main(int argc, char **argv)
{
	if (!glfwInit()) {
		throw std::runtime_error("ERROR: Could not initialize GLFW");
	}

	if (!glfwVulkanSupported()) {
		throw std::runtime_error("ERROR: GLFW does not support Vulkan");
	}

	cam.model = glm::inverse(glm::lookAt(glm::vec3(1, 2.0, -11), glm::vec3(0), glm::vec3(0, 1, 0)));

	if (argc < 2) {
		throw std::runtime_error("you have to specify a filename ... for now");
	}

	auto sceneConfig = load_scene_config(argv[1]);

	{
		Renderer renderer;
		auto *window = createWindow(renderer.ctx, sceneConfig.name);
		renderer.init();
		auto width  = renderer.ctx.swapchain.width;
		auto height = renderer.ctx.swapchain.height;

		{
			RenderGraph::Graph graph = load_graph(sceneConfig.rendergraph_file, width, height);
			graph.createRenderQueue(renderer.queue, "imgui/imgui");
			initImGui(window, graph, renderer);

			custom_init(window, graph, renderer, sceneConfig);
			graph.configureRenderer(&renderer);
			graph.buildDependencyList();
			glfwSetKeyCallback(window, keyboardCallback);
			mainLoop(window, graph, renderer);
		}
	}
	glfwTerminate();
	return 0;
}
