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
    Array<const char *>        &instanceExtensionsOut,
    vk::PhysicalDeviceFeatures &deviceFeaturesOut);

void acquire_instance_extensions(App           &app,
                                 Array<const char*> &instanceExtensionsOut,
                                 vk::PhysicalDeviceFeatures &deviceFeaturesOut)
{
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

void acquire_device_extensions(App                 &app,
                               vk::PhysicalDevice   physicalDevice,
                               Array<const char *> &deviceExtensionsOut)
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

void custom_present(App                &app,
                    RenderGraph::Graph &graph,
                    Renderer           &renderer)
{
	for (auto &experiment : app.experiments.list) {
		experiment.present(app, graph, renderer);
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

void resize(RenderGraph::Graph &graph,
            Renderer           &renderer,
            SceneConfig        &config,
            uint32_t            idx)
{
	renderer.waitIdle();
	static Array<bool> outdated_images;
	if (outdated_images.empty()) {
		outdated_images.resize(graph.imageNodes.size());
	}
	std::memset(
	    outdated_images.begin(), 0, outdated_images.size() * sizeof(bool));

    //only relevant for primary window
	if (idx == 0) {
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
			camera.res = glm::ivec2(renderer.ctx.swapchains[0].width,
			                        renderer.ctx.swapchains[0].height);
		}
	}

	// mark all images that inherit the swapchain resolution
	for (int i = 0; i < graph.imageNodes.size(); ++i) {
		auto &imgNode = graph.imageNodes[i];
		if (imgNode.swapchain_idx != ~0u && imgNode.swapchain_idx == idx) {
			imgNode.width =
			    renderer.ctx.swapchains[imgNode.swapchain_idx].width;
			imgNode.height =
			    renderer.ctx.swapchains[imgNode.swapchain_idx].height;
		} else if (imgNode.inherit_swapchain_resolution ==
		           RenderGraph::ImageNode::SWAPCHAIN) {
			// all images inherit from the main swapchain
			outdated_images[i] = true;
		}
	}

	// find all renderpasses that inherit the swapchain resolution and
	// mark their output images
	if (idx == 0) {
		for (auto &rpNode : graph.renderPassNodes) {
			if (!rpNode.inherit_swapchain_resolution) continue;
			// all renderpasses inherit from the main swapchain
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
	}

	for (int i = 0; i < graph.imageNodes.size(); ++i) {
		if (outdated_images[i] && graph.imageNodes[i].swapchain_idx == ~0u) {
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
			descNode.update();
		}
	}

    if (idx == 0) {
		for (auto &rpNode : graph.renderPassNodes) {
			if (!rpNode.inherit_swapchain_resolution) { continue; }
			rpNode.init(&graph, &renderer);

			for (auto pIdx : rpNode.pipelines) {
				auto &pNode = graph.pipelineNodes[pIdx];
				pNode.create(&graph, &renderer);
			}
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
	for (auto &cam : app.cameras) { cam.vel = glm::vec3(0); }
	auto start = clock::now();
	initKeyState();
	auto &scene = app.scenes.sub(app.active_scene);

	while (!app.finished) {
		glfwPollEvents();

		renderer.waitForLastFrame();
		for (int i = 0; i < app.windows.size(); ++i) {
			renderer.prepareDraw(i);
		}
		auto now = clock::now();
		update(app,
		       graph,
		       renderer,
		       renderer.currentFrame,
		       std::chrono::nanoseconds(start - now).count() /
		           float(std::nano::den));
		start = now;

		renderer.draw(graph.queues[0]);
		custom_present(app, graph, renderer);

		for (int i = 0; i < app.windows.size(); ++i) {
			if (!renderer.present(i)) {
				resize(graph, renderer, sceneConfig, i);
				continue;
			}
		}
		renderer.nextFrame();

		if (!app.paused) ++app.commonGPUState.s;

		for (Window &window : app.windows.list) {
			app.finished |= glfwWindowShouldClose(window.glfwWindow);
		}
	}
}

void init_common(RenderGraph::Graph &graph, Renderer &renderer)
{
	// take maximum to make sure the image can be rendererd
	auto &scene          = app.scenes.sub(app.active_scene);
	app.commonGPUState.s = 0;
	uint32_t width       = 0;
	uint32_t height      = 0;
	for (uint32_t i = 0; i < renderer.ctx.swapchains.size(); ++i) {
		width  = std::max(width, renderer.ctx.swapchains[i].width);
		height = std::max(height, renderer.ctx.swapchains[i].height);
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

	app.imgui_windows.insert("Viewport");
	app.imgui_windows.insert("RenderGraph");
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

	bool        printModules       = false;
	bool        printRenderGraph   = false;
	uint32_t    preferredDeviceIdx = 0;
	const char *scene_file         = nullptr;
	for (int i = 1; i < argc; ++i) {
		if (!strcmp(argv[i], "--device")) {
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
	load_window_info(app, sceneConfig);

	{
		Array<const char *> instanceExtensions;
		Array<const char *> deviceExtensions;

		vk::PhysicalDeviceFeatures deviceFeatures;

		// get instance extensions and device features
		// latter will be used to query compatible physical device
		acquire_instance_extensions(app, instanceExtensions, deviceFeatures);

		dbreached;
		// renderer ctor creates only a context with
		// a physical device / not logical
		Renderer renderer(instanceExtensions, preferredDeviceIdx);
		dbout(renderer.ctx.surfaces);
		dbout(instanceExtensions);

		dbout(renderer.ctx.layers);
		dbout((const void*)renderer.ctx.instance);

		// now desired device extensions can be queried
		acquire_device_extensions(
		    app, renderer.ctx.physicalDevice, deviceExtensions);
		dbreached;

		// and the context can be fully created (logical)
		renderer.ctx.finishLogicalCreation(deviceExtensions);

		dbreached;
		// setup windows
		//
		for (Window &window : app.windows.list) { window.setup(&renderer); }

		glfwSetKeyCallback(app.windows.sub(0).glfwWindow, keyboardCallback);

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

			RenderGraph::Graph *graph =
			    cfg::parse_render_graph(&renderer, parser, app.windows.size());
			if (graph->renderPassNodeMap.contains("imgui/imgui")) {
				graph->createRenderQueue("imgui/imgui");
				gui_init(app.windows.sub(0).glfwWindow, *graph, renderer);
			} else {
				graph->createRenderQueue(graph->renderPassNodes.last().name);
				glfwSetMouseButtonCallback(app.windows.sub(0).glfwWindow, mousePressCallback);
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
