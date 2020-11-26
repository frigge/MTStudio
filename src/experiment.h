#pragma once

#include "str.h"
#include "any.h"

class GLFWwindow;

struct SceneConfig;
struct App;
struct Renderer;

namespace RenderGraph
{
	struct Graph;
}

typedef void (*init_fn_t)(App &               app,
                          GLFWwindow *        window,
                          RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          const SceneConfig & cfg);

enum class GuiCallbackType;
typedef void (*update_fn_t)(
    App &app, RenderGraph::Graph &, Renderer &, uint32_t, float);
typedef bool (*gui_update_fn_t)(GuiCallbackType);

typedef void (*destruct_fn_t)();

struct MT_DLL_EXPORT Experiment
{
	Experiment(const String &filename_);
	Experiment(const Experiment &other) = delete;
	Experiment(Experiment &&other);

	~Experiment();

	Experiment & operator=(const Experiment &other) = delete;
	Experiment & operator=(Experiment &&other);

	void     close();
	void     init(App &               app,
	              GLFWwindow *        window,
	              RenderGraph::Graph &graph,
	              Renderer &          renderer,
	              const SceneConfig & cfg);

	void update(App &app, RenderGraph::Graph &, Renderer &, uint32_t, float);

	void *   try_load();
	uint64_t last_written();
	void     reload();

	String        filename;
	Array<Any>    settings;
	init_fn_t     init_fn{nullptr};
	update_fn_t   update_fn{nullptr};
	destruct_fn_t destruct_fn{nullptr};
	void *        handle{nullptr};
	uint64_t      load_time{0};
};

extern "C" void MT_DLL_EXPORT init_experiment(App &               app,
                                              GLFWwindow *        window,
                                              RenderGraph::Graph &graph,
                                              Renderer &          renderer,
                                              const SceneConfig & cfg);
