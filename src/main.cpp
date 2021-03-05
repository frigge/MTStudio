#include <vector>

#include <chrono>
#include <thread>

#include "vulkan_include.h"
#include <GLFW/glfw3.h>

#include "glm_include.h"
#include "glm/gtc/type_ptr.hpp"

#include "debug_helper.h"

#include "renderer.h"
#include "rendergraph_parser.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "gui.h"

// TODO: kinda ugly to place here
typedef void (*present_fn)(
    App &, RenderGraph::Graph &, Renderer &, uint32_t, float);

typedef bool (*get_instance_extensions_fn)(
    Array<String> &             instanceExtensionsOut,
    vk::PhysicalDeviceFeatures &deviceFeaturesOut);


void acquire_instance_extensions(App &          app,
                                 Array<String> &instanceExtensionsOut,
                                 vk::PhysicalDeviceFeatures &deviceFeaturesOut)
{
	// give every experiment the chance to invite its instance-level extensions
	// to the party
	for (auto &cur : app.experiments) {
		auto inst_fn = cur.get_proc_addr<get_instance_extensions_fn>(
		    "get_instance_extensions");
		if (inst_fn) { inst_fn(instanceExtensionsOut, deviceFeaturesOut); }
	}

	// extra: glfw instance extensions
	uint32_t     count;
	char const **glfwext = glfwGetRequiredInstanceExtensions(&count);
	printf("required vulkan extensions by glfw:\n");
	for (uint32_t i = 0u; i < count; i++) {
		instanceExtensionsOut.add(glfwext[i]);
		printf("\t%s\n", glfwext[i]);
	}
}

void acquire_device_extensions(App &              app,
                               vk::PhysicalDevice physicalDevice,
                               Array<String> &    deviceExtensionsOut)
{
	// every experiment gets the chance to add its device extensions
	for (auto &cur : app.experiments) {
		auto dev_fn = cur.get_proc_addr<get_device_extensions_fn>(
		    "get_device_extensions");
		if (dev_fn) { dev_fn(physicalDevice, deviceExtensionsOut); }
	}
}


void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            GLFWwindow *        window,
            uint32_t            idx,
            float               delta)
{
	uint32_t camIdx = app.scenes.sub(app.active_scene).camIdx;
	app.reset |=
	    app.state.mouse.moved ||
	    (app.state.keyboard.pressed[GLFW_KEY_LAST] ||
	     glm::dot(app.cameras[camIdx].vel, app.cameras[camIdx].vel) > 0.001f);

	auto &scene = app.scenes.sub(app.active_scene);
	if (app.reset) {
		app.commonGPUState.s = 0;
		app.reset            = false;
	}

	for(RenderGraph::BufferNode& bufferNode : graph.bufferNodes) {
		if(bufferNode.name.endsWith("common_state")) {
            BufferMapper mapper(bufferNode.buffers[idx]);
            std::memcpy(mapper.data, &app.commonGPUState, sizeof(CommonGPUState));
		}
	}

	for (auto fn : app.update_callbacks) { fn(graph, renderer, idx, delta); }

	if (graph.renderPassNodeMap.contains("imgui/imgui")) {
		gui_begin(app);
	}
	for (auto &experiment : app.experiments) {
		experiment.checkAndReload();
		experiment.update(app, graph, renderer, idx, delta);
	}
	if (graph.renderPassNodeMap.contains("imgui/imgui")) {
		gui_update(app, window, graph, renderer, delta, renderer.currentFrame);
		gui_end(graph, renderer, idx);
	}
}
App app;

void mousePressCallback(GLFWwindow *window, int button, int action, int mods)
{
	if (action == GLFW_PRESS) { app.state.mouse.pressed = true; }

	if (action == GLFW_RELEASE) { captureMouse(app, window); }
}

void keyboardCallback(
    GLFWwindow *window, int key, int scancode, int action, int mods)
{
	if (app.state.mouse.captured) {
		if (action == GLFW_PRESS) {
			app.state.keyboard.pressed[key]           = true;
			app.state.keyboard.pressed[GLFW_KEY_LAST] = true;
		} else if (action == GLFW_RELEASE) {
			app.state.keyboard.pressed[key]           = false;
			app.state.keyboard.pressed[GLFW_KEY_LAST] = false;

			if (key == GLFW_KEY_ESCAPE) {
				app.state.mouse.captured = false;
				glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
			}
		}
	} else {
		if (action == GLFW_RELEASE) {
			if (key == GLFW_KEY_W) {
				app.transMode = TransformationMode::Translation;
			}
			if (key == GLFW_KEY_E) {
				app.transMode = TransformationMode::Rotation;
			}
			if (key == GLFW_KEY_R) {
				app.transMode = TransformationMode::Scale;
			}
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
	auto &scene  = app.scenes.sub(app.active_scene);
	auto &cam    = app.cameras[scene.camIdx];
	auto &camobj = scene.objects[cam.objIdx];
	auto &model  = scene.transformations[camobj.transformationIdx];
	auto  axis   = glm::vec3(model[0]);

	glm::mat3 rotation =
	    glm::mat3(glm::rotate(glm::mat4(1), value * PI * -1.f, axis));

	return rotation;
}

void updateCamera(GLFWwindow *        window,
                  RenderGraph::Graph &graph,
                  Renderer &          renderer,
                  float               delta,
                  float               sensitivity = 0.2f)
{
	glm::dvec2 pos;
	glfwGetCursorPos(window, &pos.x, &pos.y);
	glm::vec2 newpos(pos);

	auto &scene  = app.scenes.sub(app.active_scene);
	auto &cam    = app.cameras[scene.camIdx];
	auto &camobj = scene.objects[cam.objIdx];
	auto &model  = scene.transformations[camobj.transformationIdx];
	glm::mat3 rotation(model);
	glm::vec4 translation = model[3];

	app.state.mouse.moved = false;
	if (app.state.mouse.captured) {
		glm::ivec2 size;
		glfwGetWindowSize(window, &size.x, &size.y);

		glm::vec2 dist        = newpos - app.state.mouse.pos;
		app.state.mouse.moved = glm::dot(dist, dist) > 0.1f;

		dist /= glm::vec2(size);
		dist *= sensitivity;

		auto yaw   = yawCamera(dist.x);
		auto pitch = pitchCamera(dist.y);
		model      = yaw * pitch * rotation;
	}

	glm::vec3 x = rotation[0];
	glm::vec3 y = rotation[1];
	glm::vec3 z = rotation[2];
	x *= cam.speed * delta;
	y *= cam.speed * delta;
	z *= cam.speed * delta;

	bool key_pressed = false;
	if (app.state.keyboard.pressed[GLFW_KEY_W]) {
		cam.vel -= z;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_S]) {
		cam.vel += z;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_A]) {
		cam.vel -= x;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_D]) {
		cam.vel += x;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_Q]) {
		cam.vel -= y;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_E]) {
		cam.vel += y;
		key_pressed = true;
	}

	if (!key_pressed) cam.vel += cam.vel * -1.f * std::min(0.999999999f, 1.0f);

	if (glm::length(cam.vel) > 10.f) cam.vel = glm::normalize(cam.vel) * 10.f;

	translation += glm::vec4(cam.vel * delta, 0);
	model[3] = translation;

	updateCameraBuffer(app, graph, renderer, cam, renderer.currentFrame);

	app.state.mouse.pos = newpos;
}

void initKeyState()
{
	for (int i = 0; i < GLFW_KEY_LAST; ++i) {
		app.state.keyboard.pressed[i] = false;
	}
}

struct ResizeHandler
{
	Renderer *          renderer;
	Device *            ctx;
	RenderGraph::Graph *graph;
	void                resize(GLFWwindow *win, int width, int height)
	{
		ctx->resize();

		for (auto &rpNode : graph->renderPassNodes) {
			rpNode.init(graph, renderer);
		}
	}
};

ResizeHandler resizeHandlerTmp;


GLFWwindow *createWindow(Device &ctx, std::string name)
{
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	GLFWwindow *window = glfwCreateWindow(1920, 1080, name.c_str(), NULL, NULL);
	{  // Temporary resize handler struct
		resizeHandlerTmp.ctx = &ctx;
		// glfwSetWindowSizeCallback(
		//     window, [](GLFWwindow *window, int width, int height) {
		// 	    resizeHandlerTmp.resize(window, width, height);
		//     });
	}

	if (!window) {
		throw std::runtime_error("ERROR: Could not create GLFW Window");
	}

	VkResult err = glfwCreateWindowSurface(
	    ctx.instance,
	    window,
	    nullptr,
	    reinterpret_cast<VkSurfaceKHR *>(&(ctx.surface)));

	if (err) {
		throw std::runtime_error("ERROR: Could not create Vulkan Surface on GLFW Window");
		return nullptr;
	}

	return window;
}

void mainLoop(App &               app,
              GLFWwindow *        window,
              RenderGraph::Graph &graph,
              Renderer &          renderer)
{
	using namespace std::chrono_literals;
	using clock = std::chrono::high_resolution_clock;
	float delta{0};
	for (auto &cam : app.cameras) { cam.vel = glm::vec3(0); }
	auto start = clock::now();
	initKeyState();
	auto &scene = app.scenes.sub(app.active_scene);

	// specific hmd presenter module access for additional
	// calls (update, render, present)
	Experiment *const pHmdPresenter =
	    (app.experimentMap.contains("hmd_presenter"))
	        ? &app.experiments[app.experimentMap["hmd_presenter"]]
	        : nullptr;
	present_fn hmd_present_function =
	    (pHmdPresenter)
	        ? pHmdPresenter->get_proc_addr<present_fn>("hmd_present")
	        : nullptr;

	while (!app.finished) {
		glfwPollEvents();

		auto idx = renderer.prepareDraw();
		if (!app.scenes.list.empty()) updateCamera(window, graph, renderer, delta);
		update(app, graph, renderer, window, renderer.currentFrame, delta);
		renderer.draw(graph.queues[0]);
		if (hmd_present_function)
			hmd_present_function(app, graph, renderer, idx, delta);
		renderer.present(idx);

		if (!app.paused)
			++app.commonGPUState.s;
		auto end = clock::now();
		delta    = std::chrono::nanoseconds(end - start).count() /
		        float(std::nano::den);
		start = end;
		app.finished = glfwWindowShouldClose(window);
	}
}

void init_common(RenderGraph::Graph &graph, Renderer &renderer)
{
	auto &scene = app.scenes.sub(app.active_scene);
	app.commonGPUState.s    = 0;
	auto width              = renderer.ctx.swapchain.width;
	auto height             = renderer.ctx.swapchain.height;
	app.commonGPUState.size = glm::ivec2(width, height);
	for (RenderGraph::BufferNode &bufferNode : graph.bufferNodes) {
		if(bufferNode.name.endsWith("common_state")) {
            bufferNode.size  = sizeof(CommonGPUState);
        }
	}
	if (graph.bufferNodeMap.contains("lights")) {
		auto &lightBufferNode = graph.getBufferNode("lights");
		lightBufferNode.size  = sizeof(PointLight) * MAX_LIGHTS;
		lightBufferNode.create(&graph, &renderer);
	}

	app.windows.add("Viewport");
	app.windows.add("RenderGraph");
}

int main(int argc, char **argv)
{
	if (!glfwInit()) {
		fprintf(stderr, "ERROR: Could not initialize GLFW\n");
		exit(EXIT_FAILURE);
	}

	if (!glfwVulkanSupported()) {
		fprintf(stderr, "ERROR: GLFW does not support Vulkan\n");
		exit(EXIT_FAILURE);
	}

	if (argc < 2) {
		fprintf(stderr, "you have to specify a filename ... for now\n");
		exit(EXIT_FAILURE);
	}

	auto *scene_file   = argv[1];
	auto  sceneConfig  = load_scene_config(scene_file);
	auto  scene_folder = cfg::extract_folder(StringView(scene_file));

	Array<String> rendergraph_searchpaths;
	rendergraph_searchpaths.add("../rendergraphs/");
	rendergraph_searchpaths.add("./");
	rendergraph_searchpaths.add("../");
	rendergraph_searchpaths.add(String(scene_folder));
	load_experiments(app, rendergraph_searchpaths, sceneConfig);

	{
		Array<String>              instanceExtensions, deviceExtensions;
		vk::PhysicalDeviceFeatures deviceFeatures;

		// get instance extensions and device features
		// latter will be used to query compatible physical device
		acquire_instance_extensions(app, instanceExtensions, deviceFeatures);

		// renderer ctor creates only a context with
		// a physical device / not logical
		Renderer renderer(instanceExtensions, deviceFeatures);

		// now desired device extensions can be queried
		acquire_device_extensions(
		    app, renderer.ctx.physicalDevice, deviceExtensions);

		// and the context can be fully created (logical)
		renderer.ctx.finishLogicalCreation(deviceExtensions, deviceFeatures);

		auto *window = createWindow(renderer.ctx, sceneConfig.name.begin());
		glfwSetKeyCallback(window, keyboardCallback);
		renderer.ctx.swapchain.setup(renderer.ctx);
		renderer.init();

		{
			RenderGraph::Graph graph = cfg::load_render_graph(
			    sceneConfig.rendergraph_file, rendergraph_searchpaths);

			if (graph.renderPassNodeMap.contains("imgui/imgui")) {
				graph.createRenderQueue("imgui/imgui");
				gui_init(window, graph, renderer);
			} else {
				graph.createRenderQueue(graph.renderPassNodes.last().name);
				glfwSetMouseButtonCallback(window, mousePressCallback);
			}

			init_common(graph, renderer);
			init_experiments(app, window, graph, renderer, sceneConfig);

			graph.configureRenderer(&renderer);
			mainLoop(app, window, graph, renderer);
			renderer.ctx.dev.waitIdle();
			app.gui_callbacks.clear();
			app.experiments.clear();
		}
	}
	glfwTerminate();
	return 0;
}
