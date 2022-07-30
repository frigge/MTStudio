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

typedef void (*update_fn_t)(
    App &app, RenderGraph::Graph &, Renderer &, uint32_t, float);

typedef void (*present_fn_t)(App &, RenderGraph::Graph &, Renderer &, uint32_t);

typedef void (*destruct_fn_t)();

struct MT_DLL_EXPORT Experiment
{
	Experiment(const String &name_, const String &filename_);
	Experiment(const Experiment &other) = delete;
	Experiment(Experiment &&other);

	~Experiment();

	Experiment & operator=(const Experiment &other) = delete;
	Experiment & operator=(Experiment &&other);

	void     close(bool destruct = false);
	void     init(App &               app,
	              GLFWwindow *        window,
	              RenderGraph::Graph &graph,
	              Renderer &          renderer,
	              const SceneConfig & cfg);

	void update(App &app, RenderGraph::Graph &, Renderer &, uint32_t, float);

	void present(App &app, RenderGraph::Graph &, Renderer &, uint32_t);

	template<typename F>
	F get_proc_addr(String str, bool verbose = true)
	{
		F ret = nullptr;
#if defined(linux) || defined(__APPLE__)
		ret = (F)dlsym(handle, str.begin());
#elif defined(WIN32)
		ret = (F)GetProcAddress((HMODULE)handle, str.begin());
#endif
		if (!ret && verbose) {
			fprintf(stderr,
			        "ERROR: Experiment \"%s\" does not export a function "
			        "called \"%s\"\n",
			        name.begin(),
			        str.begin());
		}
		return ret;
	}

	void     try_load();
	uint64_t last_written();
	bool     checkAndReload();

	String        name;
	String        filename;
	Array<Any>    settings;
	init_fn_t     init_fn{nullptr};
	update_fn_t   update_fn{nullptr};
	present_fn_t  present_fn{nullptr};
	destruct_fn_t destruct_fn{nullptr};
	void *        handle{nullptr};
	uint64_t      load_time{0};
};

extern "C" {
void MT_DLL_EXPORT init_experiments(App &               app,
                                    RenderGraph::Graph &graph,
                                    Renderer &          renderer,
                                    const SceneConfig & cfg);

void MT_DLL_EXPORT load_experiments(App &              app,
                                    Array<String> &    searchpaths,
                                    const SceneConfig &cfg);
}
