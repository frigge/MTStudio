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

struct WindowParams
{
	bool     fullscreen = false;
	uint32_t monitor_nr = 0;
	uint32_t width      = 1920;
	uint32_t height     = 1080;
};

struct WindowSettings
{
	uint32_t            window_count = 1;
	Array<WindowParams> params;
} window_settings;

typedef bool (*get_instance_extensions_fn)(
    Array<String>              &instanceExtensionsOut,
    vk::PhysicalDeviceFeatures &deviceFeaturesOut);

void load_window_info(const SceneConfig &cfg)
{
	for (auto &node : cfg.nodes) {
		if (node.type_string != "WindowSettings") continue;
		for (auto kv : node.settings.list) {
			cfg::init_kv_parser(kv);
			if (kv.key == "count") {
				window_settings.window_count = cfg::parse_int(kv.value_parser);
				break;
			}
		}
	}
	window_settings.params.resize(window_settings.window_count);

	for (auto &node : cfg.nodes) {
		if (node.type_string != "WindowSettings") continue;
		for (auto kv : node.settings.list) {
			cfg::init_kv_parser(kv);
			if (kv.key.startsWith("window")) {
				uint32_t window_nr = atoi(kv.key.replace("window", "").begin());
				bool     fullscreen(cfg::parse_bool(
                    cfg::parse_next_token(kv.value_parser).str));
				uint32_t monitor_nr(
				    cfg::parse_int(cfg::parse_next_token(kv.value_parser).str));
				window_settings.params[window_nr] = {.fullscreen = fullscreen,
				                                     .monitor_nr = monitor_nr};
			}
			if (kv.key.startsWith("size")) {
				uint32_t window_nr = atoi(kv.key.replace("size", "").begin());
				cfg::int2_t size   = cfg::parse_int2(kv.value_parser);
				window_settings.params[window_nr] = {
				    .width = uint32_t(size.x), .height = uint32_t(size.y)};
			}
		}
	}
}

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
             Array<uint32_t>            indices)
{
	return renderer.present(indices);
	for (auto &experiment : app.experiments.list) {
		experiment.present(app, graph, renderer, indices[0]);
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

GLFWwindow *createWindow(Device       &ctx,
                         std::string   name,
                         WindowParams &params)
{
	int             monitor_count = 0;
	GLFWmonitor   **monitors      = nullptr;
	int             width         = params.width;
	int             height        = params.height;
	static uint32_t window_nr     = 0;

#ifdef GOSPEL_ON_DOME
	fullscreen = true;
#endif
	if (params.fullscreen) {
		// glfw creates a fullscreen window if it gets a monitor on window
		// creation
		monitors = glfwGetMonitors(&monitor_count);
		if (!monitors) {
			fprintf(stderr, "ERROR: No monitors found\n");
			assert(false);
			exit(EXIT_FAILURE);
		}
		if (monitor_count <= params.monitor_nr) {
			fprintf(stderr, "ERROR: Not enough monitors connected\n");
			assert(false);
			exit(EXIT_FAILURE);
		}
		
		// to avoid annoying monitor-resolution-adjustment-flickering
		auto vid_mode = glfwGetVideoMode(monitors[params.monitor_nr]);
		width         = vid_mode->width;
		height        = vid_mode->height;
	}

	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	GLFWwindow *window =
	    glfwCreateWindow(width,
	                     height,
	                     name.c_str(),
	                     params.fullscreen ? monitors[params.monitor_nr] : NULL,
	                     NULL);
	if (!window) {
		fprintf(stderr, "ERROR: Could not create GLFW Window\n");
		assert(false);
		exit(EXIT_FAILURE);
	}
	printf("Successfully created GLFW window: %p\n", (void*)window);

	ctx.surfaces.add({});
	VkResult err = glfwCreateWindowSurface(
	    ctx.instance,
	    window,
	    nullptr,
	    reinterpret_cast<VkSurfaceKHR *>(&(ctx.surfaces[window_nr])));

	if (err) {
		fprintf(stderr,
		        "ERROR: Could not create Vulkan Surface on GLFW Window\n");
		assert(false);
		exit(EXIT_FAILURE);
		return nullptr;
	}

	printf("Successfully created VkSurface: %p\n", (void*)ctx.surfaces[window_nr]);
	++window_nr;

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
		// all cameras inherit from the main swapchain
		camera.res   = glm::ivec2(renderer.ctx.swapchains[0].width,
                                renderer.ctx.swapchains[0].height);
	}

	// mark all images that inherit the swapchain resolution
	for (int i = 0; i < graph.imageNodes.size(); ++i) {
		auto &imgNode = graph.imageNodes[i];
		if (imgNode.swapchain_idx != ~0u) {
			imgNode.width  = renderer.ctx.swapchains[imgNode.swapchain_idx].width;
			imgNode.height = renderer.ctx.swapchains[imgNode.swapchain_idx].height;
		} else if (imgNode.inherit_swapchain_resolution ==
		           RenderGraph::ImageNode::SWAPCHAIN) {
			// all images inherit from the main swapchain
			imgNode.width      = renderer.ctx.swapchains[0].width;
			imgNode.height     = renderer.ctx.swapchains[0].height;
			outdated_images[i] = true;
		}
	}

	// find all renderpasses that inherit the swapchain resolution and
	// mark their output images
	for (auto &rpNode : graph.renderPassNodes) {
		if (!rpNode.inherit_swapchain_resolution) continue;
		// all rp inherit from the main swapchain
		rpNode.width  = renderer.ctx.swapchains[0].width;
		rpNode.height = renderer.ctx.swapchains[0].height;

		for (auto &outputIdx : rpNode.outputs) {
			auto &imgNode = graph.imageNodes[outputIdx];
			if (imgNode.swapchain_idx != ~0u) { continue; }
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

		auto indices = renderer.prepareDraw();
		update(app, graph, renderer, renderer.currentFrame, delta);

		Array<RenderQueueElement *> last_queues;
		for (uint32_t i = 0; i < indices.size(); i++) {
			last_queues.add(&graph.queues[i]);
		}
		if (!renderer.draw(last_queues)) {
			resize(graph, renderer, sceneConfig);
			continue;
		}

		if (!present(app, graph, renderer, indices)) {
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
		app.finished = glfwWindowShouldClose(app.pWindows[0]);
	}
}

void init_common(RenderGraph::Graph &graph, Renderer &renderer)
{
	// TODO: figgure out which swapchain to use KARL
	// take maximum to make sure the image can be rendererd
	auto &scene             = app.scenes.sub(app.active_scene);
	app.commonGPUState.s    = 0;
	uint32_t width = 0, height = 0;
	for (uint32_t i = 0; i < renderer.ctx.swapchains.size(); ++i) {
		width  = glm::max(width, renderer.ctx.swapchains[i].width);
		height = glm::max(height, renderer.ctx.swapchains[i].height);
	}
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
	load_window_info(sceneConfig);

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

		// setup windows
		for (uint32_t i; i < window_settings.window_count; ++i) {
			app.pWindows.add(createWindow(renderer.ctx,
			                              sceneConfig.name.begin(),
			                              window_settings.params[i]));
		}

		// setup swapchains
		for (uint32_t i = 0; i < window_settings.window_count; ++i) {
			renderer.ctx.swapchains.add({});
			renderer.ctx.swapchains[i].setup(renderer.ctx, i);

			glfwSetKeyCallback(app.pWindows[i], keyboardCallback);
		}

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

			RenderGraph::Graph *graph = cfg::parse_render_graph(&renderer, parser, window_settings.window_count);
			if (graph->renderPassNodeMap.contains("imgui/imgui")) {
				graph->createRenderQueue("imgui/imgui");
				gui_init(app.pWindows[0], *graph, renderer); // TODO: figgure out which window to use KARL // ImGUI is only on main window
			} else {
				graph->createRenderQueue(graph->renderPassNodes.last().name);
				glfwSetMouseButtonCallback(app.pWindows[0], mousePressCallback); // TODO: figgure out which window to use KARL // mousesupport only on main window
			}
			if (graph->renderPassNodeMap.contains("red/rp")) graph->createRenderQueue("red/rp"); // TODO: dont hardcode this KARL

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
