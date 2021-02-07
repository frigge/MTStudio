
#ifdef WIN32
#include <filesystem>
#else
#include <experimental/filesystem>
#include <dlfcn.h>
#endif

#include <cassert>

#include "scene_config.h"
#include "scene_config_parser.h"
#include "experiment.h"

typedef void (*init_fn_t)(App &               app,
                          GLFWwindow *        window,
                          RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          const SceneConfig & cfg);

Experiment::Experiment(const String &filename_) :
    filename(filename_)
{
    handle = try_load();
	if (!handle) {
		fprintf(stderr, "ERROR: could not load experiment\n");
 		assert(false);
		exit(EXIT_FAILURE);
	}
}

Experiment::~Experiment() { close(); }

Experiment::Experiment(Experiment &&other) :
    filename(std::move(other.filename)),
    settings(std::move(other.settings)),
    handle(std::move(other.handle)),
    init_fn(std::move(other.init_fn)),
    update_fn(std::move(other.update_fn)),
    destruct_fn(std::move(other.destruct_fn)),
    load_time(std::move(other.load_time))
{
	other.handle = nullptr;
}

Experiment & Experiment::operator=(Experiment &&other)
{
	filename     = std::move(other.filename);
	settings     = std::move(other.settings);
	init_fn      = std::move(other.init_fn);
	update_fn    = std::move(other.update_fn);
	destruct_fn  = std::move(other.destruct_fn);
	handle       = std::move(other.handle);
	load_time    = std::move(other.load_time);
	other.handle = nullptr;
	return *this;
}

void Experiment::close()
{
	if (!handle) return;

	if (destruct_fn) destruct_fn();

#if defined(linux) || defined(__APPLE__)
	dlclose(handle);
#elif defined(WIN32)
// TODO implement for windows
#endif
	handle    = nullptr;
	update_fn = nullptr;
	init_fn   = nullptr;
}

void Experiment::init(App &               app,
                      GLFWwindow *        window,
                      RenderGraph::Graph &graph,
                      Renderer &          renderer,
                      const SceneConfig & cfg)
{
	init_fn(app, window, graph, renderer, cfg);
}

void Experiment::update(App &               app,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        uint32_t            idx,
                        float               delta)
{
	if (update_fn) update_fn(app, graph, renderer, idx, delta);
}

void *Experiment::try_load()
{
	void *new_handle{nullptr};
	uint64_t old_load_time = load_time;
#if defined(linux) || defined(__APPLE__)
	new_handle = dlopen(filename.begin(), RTLD_NOW | RTLD_GLOBAL);
	char *err = dlerror();
	if (err) {
		printf("ERROR: %s\n", err);
		if(new_handle) dlclose(new_handle);
		return nullptr;
	}

	init_fn = (init_fn_t)dlsym(new_handle, "init");
	if (!init_fn) {
		if (new_handle) dlclose(new_handle);
		fprintf(stderr, "ERROR: couldn't load init function\n");
		assert(false);
		exit(EXIT_FAILURE);
	}
	update_fn   = (update_fn_t)dlsym(new_handle, "update");
	destruct_fn = (destruct_fn_t)dlsym(new_handle, "destruct");

#elif defined(WIN32)
	new_handle = LoadLibraryA(filename.begin());
	if (!new_handle) {
		GetLastError();
		return nullptr;
	}

	init_fn = (init_fn_t)GetProcAddress((HMODULE)new_handle, "init");
	update_fn = (update_fn_t)GetProcAddress((HMODULE)new_handle, "update");
	destruct_fn =
	    (destruct_fn_t)GetProcAddress((HMODULE)new_handle, "destruct");
#endif
	load_time = last_written();
	if (load_time == old_load_time) {
#if defined(linux) || defined(__APPLE__)
		dlclose(new_handle);
#elif defined(WIN32)
		// TODO
#endif
		return nullptr;
	}
	printf("loaded experiment\n");
	return new_handle;
}

uint64_t Experiment::last_written()
{
#ifdef WIN32
	namespace fs = std::filesystem;
#else
	namespace fs = std::experimental::filesystem;
#endif
	try {
		auto ftime = fs::last_write_time(filename.begin());
		return ftime.time_since_epoch().count();
	} catch (fs::filesystem_error &e) {
		return load_time;
	}
}

void Experiment::reload()
{
	close();
	void *new_handle = try_load();
	if (new_handle) {
		printf("reloading experiment ...\n");
		handle = new_handle;
	}
}

void load_and_init_experiment(App &               app,
                              GLFWwindow *        window,
                              RenderGraph::Graph &graph,
                              Renderer &          renderer,
                              const SceneConfig & cfg,
                              const String &      experiment)
{
	app.experiments.last().init(app, window, graph, renderer, cfg);
}

extern "C" {

#ifdef EXCLUSIVE_EXPERIMENT
void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg);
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
#ifdef WIN32
	const char *lib_pref = "";
	const char *lib_ext  = ".dll";

#ifdef DEBUG
#define MT_DLL_PATH_DEBUG_OR_RELEASE "/Debug/"
#else
#define MT_DLL_PATH_DEBUG_OR_RELEASE "/Release/"
#endif
#else
	const char *lib_pref = "lib";
	const char *lib_ext = ".so";

#define MT_DLL_PATH_DEBUG_OR_RELEASE /**/
#endif

	for (const auto &experiment_name : cfg.experiment_files) {
		StringBuilder builder;
		builder.add("./modules/" MT_DLL_PATH_DEBUG_OR_RELEASE);
		builder.add(lib_pref);
		builder.add(experiment_name);
		if (!experiment_name.contains("_experiment"))
			builder.add("_experiment");
		builder.add(lib_ext);

		String exp_filename = builder.build();

		if (!exp_filename.empty()) {
			app.experimentMap.insert(experiment_name, app.experiments.size());
			app.experiments.add(exp_filename);
			load_and_init_experiment(
			    app, window, graph, renderer, cfg, exp_filename);
		} else {
			fprintf(stderr,
			        "ERROR: could not find module: %s (expected file: %s)\n",
			        cfg.name.begin(),
			        exp_filename.begin());
			exit(EXIT_FAILURE);
		}
	}
}
}
