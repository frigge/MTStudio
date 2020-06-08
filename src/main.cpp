#include <vector>

#include <chrono>
#include <thread>

#include <vulkan/vulkan.hpp>
#include <GLFW/glfw3.h>

#include "glm_include.h"
#include "glm/gtc/type_ptr.hpp"

#ifdef WIN32
#include <filesystem>
#else
#include <experimental/filesystem>
#endif

#include "debug_helper.h"

#include "renderer.h"
#include "rendergraph_parser.h"
#include "scene_config.h"

#include "scene_config_parser.h"

#include "gui.h"

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	uint32_t camIdx = app.scenes[app.active_scene].camIdx;
	app.reset |=
	    app.state.mouse.moved ||
	    (app.state.keyboard.pressed[GLFW_KEY_LAST] ||
	     glm::dot(app.cameras[camIdx].vel, app.cameras[camIdx].vel) > 0.001f);

	if (app.reset) {
		app.commonGPUState.s = 0;
		app.reset            = false;
	}
	if (graph.bufferNodeMap.contains("common_state")) {
		auto &stateBufferNode = graph.getBufferNode("common_state");
		BufferMapper mapper(renderer.ctx.dev, stateBufferNode.buffers[idx]);
		std::memcpy(mapper.data, &app.commonGPUState, sizeof(CommonGPUState));
	}

	if (graph.bufferNodeMap.contains("lights")) {
		auto &       lightBufferNode = graph.getBufferNode("lights");
		BufferMapper mapper(renderer.ctx.dev, lightBufferNode.buffers[0]);

		auto *data = (PointLight*) mapper.data;
		data->pos   = app.commonSettings.lightSettings.point_light_pos;
		data->color = glm::vec4(glm::vec3(app.commonSettings.lightSettings.light_intensity), 1);
	}

	for (auto fn : app.update_callbacks) { fn(graph, renderer, idx, delta); }
}

typedef void (*init_fn_t)(App &               app,
                          GLFWwindow *        window,
                          RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          const SceneConfig & cfg);

void load_and_init_experiment(App &               app,
                              GLFWwindow *        window,
                              RenderGraph::Graph &graph,
                              Renderer &          renderer,
                              const SceneConfig & cfg,
                              const String &      experiment)
{
	if (!experiment.contains("experiment")) return;
	static Array<void*> lib_handles;
#ifdef linux
	void *lib = dlopen(experiment.begin(), RTLD_LAZY);
	char *err = dlerror();
	if (err) {
		printf("ERROR: %s\n", err);
		exit(EXIT_FAILURE);
	}

	lib_handles.add(lib);

	init_fn_t init_fn = (init_fn_t)dlsym(lib, "init");

#elif defined(WIN32)
	auto lib = LoadLibraryA(experiment.begin());
	if (!lib) {
		GetLastError();
		exit(EXIT_FAILURE);
	}

	lib_handles.add(lib);

	init_fn_t init_fn = (init_fn_t)GetProcAddress(lib, "init");
#endif

	if(!init_fn) {
		printf("ERROR: couldn't load init function\n");
		exit(EXIT_FAILURE);
	}
	init_fn(app, window, graph, renderer, cfg);
}
#ifdef EXCLUSIVE_EXPERIMENT

extern "C" {
void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg);
}
#endif

void init_experiment(App &               app,
                     GLFWwindow *        window,
                     RenderGraph::Graph &graph,
                     Renderer &          renderer,
                     const SceneConfig & cfg)
{
	if (graph.bufferNodeMap.contains("scene_geometry/vp")) {
		auto &vpBufferNode = graph.getBufferNode("scene_geometry/vp");
		vpBufferNode.size  = sizeof(glm::mat4) * 2;
	}

#ifdef EXCLUSIVE_EXPERIMENT
	init(app, window, graph, renderer, cfg);
	return;
#endif

	static int exp_filename_idx{-1};
	String     exp_filename;
#ifdef WIN32
	namespace fs         = std::filesystem;
	const char *lib_pref = "";
	const char *lib_ext  = ".dll";

#ifdef DEBUG
#define MT_DLL_PATH_DEBUG_OR_RELEASE "/Debug"
#else
#define MT_DLL_PATH_DEBUG_OR_RELEASE "/Release"
#endif
#else
	namespace fs         = std::experimental::filesystem;
	const char *lib_pref = "lib";
	const char *lib_ext  = ".so";

#define MT_DLL_PATH_DEBUG_OR_RELEASE /**/
#endif

	for (auto &f : fs::directory_iterator("./modules" MT_DLL_PATH_DEBUG_OR_RELEASE)) {
		String filename = f.path().string().c_str();
		if (filename.contains(lib_ext) && filename.contains(cfg.name.c_str())) {
			exp_filename = filename;
			break;
		}
	}

	if (!exp_filename.empty())
		load_and_init_experiment(app, window, graph, renderer, cfg, exp_filename);
	else {
		fprintf(stderr,
		        "ERROR: could not find module: %s (expected file: %s%s%s)\n",
		        cfg.name.c_str(),
		        lib_pref,
		        cfg.name.c_str(),
		        lib_ext);
		exit(EXIT_FAILURE);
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
	uint32_t camIdx = app.scenes[app.active_scene].camIdx;
	auto     axis   = glm::vec3(app.cameras[camIdx].model[0]);

	glm::mat3 rotation =
	    glm::mat3(glm::rotate(glm::mat4(1), value * PI * -1.f, axis));

	return rotation;
}

void updateCamera(GLFWwindow *window, float delta, float sensitivity = 0.2f)
{
	glm::dvec2 pos;
	glfwGetCursorPos(window, &pos.x, &pos.y);
	glm::vec2 newpos(pos);

	uint32_t  camIdx = app.scenes[app.active_scene].camIdx;
	glm::mat3 rotation(app.cameras[camIdx].model);
	glm::vec4 translation = app.cameras[camIdx].model[3];

	app.state.mouse.moved = false;
	if (app.state.mouse.captured) {
		glm::ivec2 size;
		glfwGetWindowSize(window, &size.x, &size.y);

		glm::vec2 dist        = newpos - app.state.mouse.pos;
		app.state.mouse.moved = glm::dot(dist, dist) > 0.1f;

		dist /= glm::vec2(size);
		dist *= sensitivity;

		auto yaw                  = yawCamera(dist.x);
		auto pitch                = pitchCamera(dist.y);
		app.cameras[camIdx].model = yaw * pitch * rotation;
	}

	glm::vec3 x = rotation[0];
	glm::vec3 y = rotation[1];
	glm::vec3 z = rotation[2];
	float     speed{40.f};
	x *= speed * delta;
	y *= speed * delta;
	z *= speed * delta;

	bool key_pressed = false;
	if (app.state.keyboard.pressed[GLFW_KEY_W]) {
		app.cameras[camIdx].vel -= z;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_S]) {
		app.cameras[camIdx].vel += z;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_A]) {
		app.cameras[camIdx].vel -= x;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_D]) {
		app.cameras[camIdx].vel += x;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_Q]) {
		app.cameras[camIdx].vel -= y;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_E]) {
		app.cameras[camIdx].vel += y;
		key_pressed = true;
	}

	if (!key_pressed)
		app.cameras[camIdx].vel +=
		    app.cameras[camIdx].vel * -1.f * std::min(0.999999999f, 1.0f);

	if (glm::length(app.cameras[camIdx].vel) > 10.f)
		app.cameras[camIdx].vel =
		    glm::normalize(app.cameras[camIdx].vel) * 10.f;

	translation += glm::vec4(app.cameras[camIdx].vel * delta, 0);
	app.cameras[camIdx].model[3] = translation;

	app.state.mouse.pos = newpos;
}

void initKeyState()
{
	for (int i = 0; i < GLFW_KEY_LAST; ++i) {
		app.state.keyboard.pressed[i] = false;
	}
}

GLFWwindow *createWindow(Device &ctx, std::string name)
{
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	GLFWwindow *window =
	    glfwCreateWindow(1920, 1080, name.c_str(), NULL, NULL);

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
	while (!glfwWindowShouldClose(window)) {
		glfwPollEvents();
		updateCamera(window, delta);

		auto idx = renderer.prepareDraw();
		String str;
		const auto &scene = app.scenes[app.active_scene];
		str.format("%s/vp", scene.modulePath.begin());
		if (graph.bufferNodeMap.contains(str)) {
			updateCameraBuffer(
				graph, renderer, str.begin(), app.cameras[scene.camIdx], renderer.currentFrame);
		}
		update(app, graph, renderer, renderer.currentFrame, delta);
		if (graph.renderPassNodeMap.contains("imgui/imgui"))
			gui_update(app, window, graph, renderer, delta, renderer.currentFrame);
		renderer.draw(graph.queues[0], renderer.currentFrame);
		renderer.present(idx);
		if (!app.paused)
			++app.commonGPUState.s;
		auto end = clock::now();
		delta    = std::chrono::nanoseconds(end - start).count() /
		        float(std::nano::den);
		start = end;
	}
}

void init_common(RenderGraph::Graph &graph, Renderer &renderer)
{
	app.commonGPUState.s    = 0;
	auto width              = renderer.ctx.swapchain.width;
	auto height             = renderer.ctx.swapchain.height;
	app.commonGPUState.size = glm::ivec2(width, height);
	if (graph.bufferNodeMap.contains("common_state")) {
		auto &stateBufferNode = graph.getBufferNode("common_state");
		stateBufferNode.size  = sizeof(CommonGPUState);
	}
	if (graph.bufferNodeMap.contains("lights")) {
		auto &lightBufferNode = graph.getBufferNode("lights");
		lightBufferNode.size  = sizeof(PointLight) * MAX_LIGHTS;
	}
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

	auto sceneConfig = load_scene_config(argv[1]);

	app.scenes.add(Scene());
	app.scenes[0].modulePath = "scene_geometry";
	app.scenes[0].camIdx          = 0;
	app.cameras.add(Camera());
	app.cameras[0].model = glm::inverse(
	    glm::lookAt(glm::vec3(0, 0, -0.6f), glm::vec3(0), glm::vec3(0, 1, 0)));

	{
		uint32_t     count;
		const char **glfwext = glfwGetRequiredInstanceExtensions(&count);
		Renderer renderer(glfwext, count);
		auto *window = createWindow(renderer.ctx, sceneConfig.name);
		glfwSetKeyCallback(window, keyboardCallback);
		renderer.ctx.swapchain.setup(renderer.ctx);
		renderer.init();
		auto width         = renderer.ctx.swapchain.width;
		auto height        = renderer.ctx.swapchain.height;
		app.cameras[0].res = glm::ivec2(width, height);

		{
			RenderGraph::Graph graph =
			    cfg::load_render_graph(sceneConfig.rendergraph_file, width, height);
			
			if (graph.renderPassNodeMap.contains("imgui/imgui")) {
				graph.createRenderQueue("imgui/imgui");
				gui_init(window, graph, renderer);
			} else {
				graph.createRenderQueue(graph.renderPassNodes.last().name);
				glfwSetMouseButtonCallback(window, mousePressCallback);
			}

			init_common(graph, renderer);
			init_experiment(app, window, graph, renderer, sceneConfig);

			graph.configureRenderer(&renderer);
			mainLoop(app, window, graph, renderer);
			renderer.ctx.dev.waitIdle();
		}
	}
	glfwTerminate();
	return 0;
}
