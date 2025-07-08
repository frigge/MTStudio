#pragma once

#include <cstdint>

struct App;
struct SceneConfig;
struct GLFWwindow;
struct Renderer;
namespace RenderGraph {
struct Graph;
}

struct Window
{
	void setup(Renderer *renderer);
	void updateSize();

	String   name;
	uint32_t idx        = 0;
	uint32_t monitor_nr = 0;
	uint32_t width      = 1920;
	uint32_t height     = 1080;
	bool     fullscreen = false;

	GLFWwindow         *glfwWindow = nullptr;
	RenderGraph::Graph *graph      = nullptr;
	Renderer           *renderer   = nullptr;
	App                *app        = nullptr;
};

void load_window_info(App &app, const SceneConfig &cfg);
