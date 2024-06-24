#include "scene_config.h"
#include "scene_config_parser.h"
#include <GLFW/glfw3.h>

#include "debug_helper.h"
#include "rendergraph.h"
#include "window.h"

void Window::setup(Renderer &renderer_)
{
	int           monitor_count = 0;
	GLFWmonitor **monitors      = nullptr;
	renderer                    = &renderer_;

#ifdef GOSPEL_ON_DOME
	fullscreen = true;
#endif
	if (fullscreen) {
		// glfw creates a fullscreen window if it gets a monitor on window
		// creation
		monitors = glfwGetMonitors(&monitor_count);
		if (!monitors) {
			fprintf(stderr, "ERROR: No monitors found\n");
			assert(false);
			exit(EXIT_FAILURE);
		}
		if (monitor_count <= monitor_nr) {
			fprintf(stderr, "ERROR: Not enough monitors connected\n");
			assert(false);
			exit(EXIT_FAILURE);
		}
		
		// to avoid annoying monitor-resolution-adjustment-flickering
		auto vid_mode = glfwGetVideoMode(monitors[monitor_nr]);
		width         = vid_mode->width;
		height        = vid_mode->height;
		glfwWindowHint(GLFW_RED_BITS, vid_mode->redBits);
		glfwWindowHint(GLFW_GREEN_BITS, vid_mode->greenBits);
		glfwWindowHint(GLFW_BLUE_BITS, vid_mode->blueBits);
		glfwWindowHint(GLFW_REFRESH_RATE, vid_mode->refreshRate);
		glfwWindowHint(GLFW_AUTO_ICONIFY, GLFW_FALSE);
	}
		
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    printf("creating a window on monitor: %i\n", monitor_nr);
	glfwWindow = glfwCreateWindow(
	    width,
	    height,
	    name.begin(),
	    fullscreen ? monitors[monitor_nr] : nullptr,
	    nullptr);
	if (!glfwWindow) {
		fprintf(stderr, "ERROR: Could not create GLFW Window\n");
		assert(false);
		exit(EXIT_FAILURE);
	}
	printf("Successfully created GLFW window: %p\n", glfwWindow);
    dbreached;
    dbout(renderer->ctx.surfaces.is_storage_frozen(), renderer->ctx.surfaces.size(), renderer->ctx.surfaces.capacity());
	renderer->ctx.surfaces.add({});
    dbreached;

	VkResult err =
	    glfwCreateWindowSurface(renderer->ctx.instance,
	                            glfwWindow,
	                            nullptr,
	                            (VkSurfaceKHR *)&renderer->ctx.surfaces[idx]);

	if (err) {
		fprintf(stderr,
		        "ERROR: Could not create Vulkan Surface on GLFW Window\n");
		assert(false);
		exit(EXIT_FAILURE);
		return;
	}
	printf("Successfully created VkSurface: %p\n", (void*)renderer->ctx.surfaces[idx]);

    renderer->ctx.swapchains.add({});
    renderer->ctx.swapchains[idx].setup(renderer->ctx, idx);
}

void load_window_info(App &app, const SceneConfig &cfg)
{
	app.windows.insert("default", {.name = "default"});
	for (auto &node : cfg.nodes) {
		if (node.type_string != "WindowSettings") continue;
		for (auto kv : node.settings.list) {
			cfg::init_kv_parser(kv);
			uint32_t monitor_nr = 0;
			bool fullscreen = cfg::parse_bool(cfg::parse_next_token(kv.value_parser).str);
			if (cfg::peek_next_token(kv.value_parser).type ==
			    cfg::Token::Type::Colon) {
				cfg::skip_next_token(kv.value_parser);
				monitor_nr =
				    cfg::parse_int(cfg::parse_next_token(kv.value_parser).str);
			}
			app.windows.insert(kv.key,
			                   {.name       = kv.key,
			                    .idx        = uint32_t(app.windows.size()),
			                    .monitor_nr = monitor_nr,
			                    .fullscreen = fullscreen,
			                    .app        = &app});
		}
	}
}

