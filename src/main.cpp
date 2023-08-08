#include <chrono>
#include <cstdlib>
#include <thread>

#include <filesystem>

#include "parser_base.h"
#include "vulkan_include.h"
#include <GLFW/glfw3.h>

#include "glm/gtc/type_ptr.hpp"
#include "glm_include.h"

#include "debug_helper.h"

#include "renderer.h"
#include "rendergraph_parser.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "gui.h"

typedef bool (*get_instance_extensions_fn)(
    Array<String>              &instanceExtensionsOut,
    vk::PhysicalDeviceFeatures &deviceFeaturesOut);

void acquire_instance_extensions(App           &app,
                                 Array<String> &instanceExtensionsOut,
                                 vk::PhysicalDeviceFeatures &deviceFeaturesOut)
{
	// give every experiment the chance to invite its instance-level extensions
	// to the party
	for (auto &cur : app.experiments.list) {
		auto inst_fn = cur.get_proc_addr<get_instance_extensions_fn>(
		    "get_instance_extensions", false);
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

void acquire_device_extensions(App               &app,
                               vk::PhysicalDevice physicalDevice,
                               Array<String>     &deviceExtensionsOut)
{
	// every experiment gets the chance to add its device extensions
	for (auto &cur : app.experiments.list) {
		auto dev_fn = cur.get_proc_addr<get_device_extensions_fn>(
		    "get_device_extensions", false);
		if (dev_fn) { dev_fn(physicalDevice, deviceExtensionsOut); }
	}
}

void update(App                &app,
            RenderGraph::Graph &graph,
            Renderer           &renderer,
            uint32_t            idx,
            float               delta)
{
	auto &scene = app.scenes.sub(app.active_scene);
	if (app.reset) {
		app.commonGPUState.s = 0;
		app.reset            = false;
	}

	for (RenderGraph::BufferNode &bufferNode : graph.bufferNodes) {
		if (bufferNode.name.endsWith("common_state") && bufferNode.usage) {
			BufferMapper mapper(bufferNode.getBuffer());
			std::memcpy(
			    mapper.data, &app.commonGPUState, sizeof(CommonGPUState));
		}
	}

	if (graph.renderPassNodeMap.contains("imgui/imgui")) {
		gui_begin(app, graph, renderer, delta);
	}
	for (auto &experiment : app.experiments.list) {
		experiment.checkAndReload();
		ImGui::PushID(experiment.name.begin());
		experiment.update(app, graph, renderer, idx, delta);
		ImGui::PopID();
	}
	if (graph.renderPassNodeMap.contains("imgui/imgui")) {
		gui_update(app, graph, renderer, delta, renderer.currentFrame);
		gui_end(graph, renderer, idx);
	}
}

bool present(App                &app,
             RenderGraph::Graph &graph,
             Renderer           &renderer,
             uint32_t            idx)
{
	return renderer.present(idx);
	for (auto &experiment : app.experiments.list) {
		experiment.present(app, graph, renderer, idx);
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

void initKeyState()
{
	for (int i = 0; i < GLFW_KEY_LAST; ++i) {
		app.state.keyboard.pressed[i] = false;
	}
}

GLFWwindow *createWindow(Device &ctx, std::string name, bool fullscreen = false)
{
	GLFWmonitor *monitor = nullptr;
	int          width   = 1920;
	int          height  = 1080;

#ifdef GOSPEL_ON_DOME
	fullscreen = true;
#endif

	// glfw creates a fullscreen window if it gets a monitor on window creation
	if (fullscreen) { monitor = glfwGetPrimaryMonitor(); }
	// to avoid annoying monitor-resolution-adjustment-flickering
	if (monitor) {
		auto vid_mode = glfwGetVideoMode(monitor);
		width         = vid_mode->width;
		height        = vid_mode->height;
	}

	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	GLFWwindow *window =
	    glfwCreateWindow(width, height, name.c_str(), monitor, NULL);
	if (!window) {
		fprintf(stderr, "ERROR: Could not create GLFW Window\n");
		assert(false);
		exit(EXIT_FAILURE);
	}
	printf("Successfully created GLFW window\n");

	VkResult err = glfwCreateWindowSurface(
	    ctx.instance,
	    window,
	    nullptr,
	    reinterpret_cast<VkSurfaceKHR *>(&(ctx.surface)));

	if (err) {
		fprintf(stderr,
		        "ERROR: Could not create Vulkan Surface on GLFW Window\n");
		assert(false);
		exit(EXIT_FAILURE);
		return nullptr;
	}

	printf("Successfully created VkSurface: %p\n", (void*)ctx.surface);

	return window;
}

void resize(RenderGraph::Graph &graph, Renderer &renderer, SceneConfig &config)
{
	renderer.waitIdle();
	static Array<bool> outdated_images;
	if (outdated_images.empty()) {
		outdated_images.resize(graph.imageNodes.size());
	}
	std::memset(
	    outdated_images.begin(), 0, outdated_images.size() * sizeof(bool));

	static Array<bool> outdated_cameras;
	if (outdated_cameras.size() != app.cameras.size()) {
		outdated_cameras.resize(app.cameras.size());
	}
	for (bool &outdated : outdated_cameras) { outdated = true; }

	for (const auto &node : config.nodes) {
		if (node.type_string != "Camera") { continue; }

		const auto &scene = app.scenes.sub(app.active_scene);
		uint32_t    camIdx{0};
		if (!node.name.empty())
			camIdx = scene.objects.get(node.name).dataIdx;
		for (const auto &kv : node.settings.list) {
			if (kv.value == "res") outdated_cameras[camIdx] = false;
		}
	}

	for (int i = 0; i < outdated_cameras.size(); ++i) {
		if (!outdated_cameras[i]) continue;

		auto &camera = app.cameras[i];
		camera.res   = glm::ivec2(renderer.ctx.swapchain.width,
                                renderer.ctx.swapchain.height);
	}

	// mark all images that inherit the swapchain resolution
	for (int i = 0; i < graph.imageNodes.size(); ++i) {
		auto &imgNode = graph.imageNodes[i];
		// swapchain is always idx 0
		if (i == 0) {
			imgNode.width  = renderer.ctx.swapchain.width;
			imgNode.height = renderer.ctx.swapchain.height;
		} else if (imgNode.inherit_swapchain_resolution ==
		           RenderGraph::ImageNode::SWAPCHAIN) {
			imgNode.width      = renderer.ctx.swapchain.width;
			imgNode.height     = renderer.ctx.swapchain.height;
			outdated_images[i] = true;
		}
	}

	// find all renderpasses that inherit the swapchain resolution and
	// mark their output images
	for (auto &rpNode : graph.renderPassNodes) {
		if (!rpNode.inherit_swapchain_resolution) continue;
		rpNode.width  = renderer.ctx.swapchain.width;
		rpNode.height = renderer.ctx.swapchain.height;

		for (auto &outputIdx : rpNode.outputs) {
			auto &imgNode = graph.imageNodes[outputIdx];
			if (imgNode.name == "swapchain") { continue; }
			if (imgNode.inherit_swapchain_resolution ==
			    RenderGraph::ImageNode::RENDERPASS) {
				imgNode.width              = rpNode.width;
				imgNode.height             = rpNode.height;
				outdated_images[outputIdx] = true;
			}
		}

		if (rpNode.depthImageIdx < ~0u) {
			auto &imgNode  = graph.imageNodes[rpNode.depthImageIdx];
			imgNode.width  = rpNode.width;
			imgNode.height = rpNode.height;
			outdated_images[rpNode.depthImageIdx] = true;
		}
	}

	for (int i = 0; i < graph.imageNodes.size(); ++i) {
		if (outdated_images[i]) {
			graph.imageNodes[i].create(&graph, &renderer);
		}
	}

	// some of the descriptorsets are now outdated
	for (auto &descNode : graph.descriptorSetNodes) {
		bool needToUpdate = false;
		for (auto &desc : descNode.descriptors) {
			if ((desc.type == vk::DescriptorType::eStorageImage ||
			     desc.type == vk::DescriptorType::eCombinedImageSampler) &&
			    outdated_images[descNode.imageViewMeta[desc.idx].imageIdx]) {
				needToUpdate = true;
				break;
			}
		}
		if (needToUpdate && descNode.idx < ~0u) {
			// auto &descriptorSet = renderer.descriptorSets[descNode.idx];
			descNode.update();
		}
	}

	for (auto &rpNode : graph.renderPassNodes) {
		if (!rpNode.inherit_swapchain_resolution) {
			renderer.passes[rpNode.idx].invalidate();
			continue;
		}
		rpNode.init(&graph, &renderer);

		for (auto pIdx : rpNode.pipelines) {
			auto &pNode = graph.pipelineNodes[pIdx];
			pNode.create(&graph, &renderer);
		}
	}
}

void mainLoop(App                &app,
              RenderGraph::Graph &graph,
              Renderer           &renderer,
              SceneConfig        &sceneConfig)
{
	using namespace std::chrono_literals;
	using clock = std::chrono::high_resolution_clock;
	float delta{0};
	for (auto &cam : app.cameras) { cam.vel = glm::vec3(0); }
	auto start = clock::now();
	initKeyState();
	auto &scene = app.scenes.sub(app.active_scene);

	while (!app.finished) {
		start = clock::now();
		glfwPollEvents();

		auto idx = renderer.prepareDraw();
		update(app, graph, renderer, renderer.currentFrame, delta);
		if (!renderer.draw(graph.queues[0])) {
			resize(graph, renderer, sceneConfig);
			continue;
		}

		if (!present(app, graph, renderer, idx)) {
			resize(graph, renderer, sceneConfig);
			continue;
		}

		if (!app.paused) ++app.commonGPUState.s;
		auto end = clock::now();
		delta    = std::chrono::nanoseconds(end - start).count() /
		        float(std::nano::den);

		// std::this_thread::sleep_for(
		//     std::chrono::milliseconds(int(std::max(0.f, 1000.f/60.f -
		//     delta))));
		app.finished = glfwWindowShouldClose(app.pWindow);
	}
}

void init_common(RenderGraph::Graph &graph, Renderer &renderer)
{
	auto &scene             = app.scenes.sub(app.active_scene);
	app.commonGPUState.s    = 0;
	auto width              = renderer.ctx.swapchain.width;
	auto height             = renderer.ctx.swapchain.height;
	app.commonGPUState.size = glm::ivec2(width, height);
	for (RenderGraph::BufferNode &bufferNode : graph.bufferNodes) {
		if (bufferNode.name.endsWith("common_state")) {
			bufferNode.size = sizeof(CommonGPUState);
		}
	}
	if (graph.bufferNodeMap.contains("lights")) {
		auto &lightBufferNode = graph.getBufferNode("lights");
		lightBufferNode.size  = sizeof(PointLight) * MAX_LIGHTS;
		lightBufferNode.create(&graph, &renderer);
	}
	if (graph.bufferNodeMap.contains("area_lights")) {
		auto &lightBufferNode = graph.getBufferNode("area_lights");
		lightBufferNode.size  = sizeof(AreaLight) * MAX_LIGHTS;
		lightBufferNode.create(&graph, &renderer);
	}

	app.windows.insert("Viewport");
	app.windows.insert("RenderGraph");
}

void print_modules(SceneConfig &cfg)
{
	printf("Modules:\n");
	for (const String &moduleName : cfg.experiment_files.list) {
		if (moduleName.contains("/")) {continue;}
		printf("\t%s\n", moduleName.begin());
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

	bool        fullscreen         = false;
	bool        printModules       = false;
	bool        printRenderGraph   = false;
	uint32_t    preferredDeviceIdx = 0;
	const char *scene_file = nullptr;
	for (int i = 1; i < argc; ++i) {
		if (!strcmp(argv[i], "-f")) { fullscreen = true; }
		else if (!strcmp(argv[i], "--device")) {
			preferredDeviceIdx = atoi(argv[++i]);
		} else if (!strcmp(argv[i], "--print-modules")) {
			printModules = true;
		} else if (!strcmp(argv[i], "--print-rendergraph")) {
			printRenderGraph = true;
		} else {
			scene_file = argv[i];
		}
	}

	SceneConfig sceneConfig  = load_scene_config(scene_file);
	StringView  scene_folder = cfg::extract_folder(StringView(scene_file));
	app.filename             = scene_file;

	app.argc = argc;
	app.argv = argv;

	if (!sceneConfig.default_output.empty())
		app.default_output = sceneConfig.default_output;

	Array<String> rendergraph_searchpaths;
	rendergraph_searchpaths.add("../rendergraphs/");
	rendergraph_searchpaths.add("./");
	rendergraph_searchpaths.add("../");
	rendergraph_searchpaths.add(String(scene_folder));

	if (printModules) {
		print_modules(sceneConfig);
		return EXIT_SUCCESS;
	}

	load_experiments(app, rendergraph_searchpaths, sceneConfig);

	{
		Array<String>              instanceExtensions, deviceExtensions;
		vk::PhysicalDeviceFeatures deviceFeatures;

		// get instance extensions and device features
		// latter will be used to query compatible physical device
		acquire_instance_extensions(app, instanceExtensions, deviceFeatures);

		// renderer ctor creates only a context with
		// a physical device / not logical
		Renderer renderer(instanceExtensions, preferredDeviceIdx);

		// now desired device extensions can be queried
		acquire_device_extensions(
		    app, renderer.ctx.physicalDevice, deviceExtensions);

		// and the context can be fully created (logical)
		renderer.ctx.finishLogicalCreation(deviceExtensions);

		app.pWindow =
		    createWindow(renderer.ctx, sceneConfig.name.begin(), fullscreen);

		renderer.ctx.swapchain.setup(renderer.ctx);

		glfwSetKeyCallback(app.pWindow, keyboardCallback);
		renderer.init();

		{
			cfg::Parser parser;
			parser.search_paths = rendergraph_searchpaths;
			for (const auto &rgFile : sceneConfig.rendergraph_files) {
				printf("Loading RenderGraph File \"%s\"\n", rgFile.begin());
				parser.parse_file(rgFile);
			}

			if (printRenderGraph) {
				for (const auto &node : parser.nodes) {
					printf("[%s:%s]\n",
					       node.type_string.begin(),
					       node.name.begin());
					for (const auto &kv : node.settings.list) {
						printf(
						    "\t%s = %s;\n", kv.key.begin(), kv.value.begin());
					}
					puts("\n");
				}
				exit(EXIT_SUCCESS);
			}

			RenderGraph::Graph *graph = cfg::parse_render_graph(&renderer, parser);

			if (graph->renderPassNodeMap.contains("imgui/imgui")) {
				graph->createRenderQueue("imgui/imgui");
				gui_init(app.pWindow, *graph, renderer);
			} else {
				graph->createRenderQueue(graph->renderPassNodes.last().name);
				glfwSetMouseButtonCallback(app.pWindow, mousePressCallback);
			}

			init_common(*graph, renderer);
			init_experiments(app, *graph, renderer, sceneConfig);

			graph->configureRenderer(&renderer);
			mainLoop(app, *graph, renderer, sceneConfig);
			renderer.waitIdle();
			app.experiments.clear();

			delete graph;
		}
	}
	glfwTerminate();
	return 0;
}
