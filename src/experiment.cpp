
#include <filesystem>
namespace fs = std::filesystem;

#ifdef WIN32
#include <strsafe.h>
#else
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

Experiment::Experiment(const String &name_, const String &filename_) :
    name(name_), filename(filename_)
{
	try_load();
	if (!handle) {
		fprintf(stderr, "ERROR: could not load module: %s\n", name.begin());
		assert(false);
		exit(EXIT_FAILURE);
	}
}

Experiment::~Experiment() { close(true); }

Experiment::Experiment(Experiment &&other) :
    filename(std::move(other.filename)),
    name(std::move(other.name)),
    settings(std::move(other.settings)),
    handle(std::move(other.handle)),
    init_fn(std::move(other.init_fn)),
    update_fn(std::move(other.update_fn)),
    present_fn(std::move(other.present_fn)),
    destruct_fn(std::move(other.destruct_fn)),
    load_time(std::move(other.load_time))
{
	other.handle = nullptr;
}

Experiment & Experiment::operator=(Experiment &&other)
{
	filename     = std::move(other.filename);
	name         = std::move(other.name);
	settings     = std::move(other.settings);
	init_fn      = std::move(other.init_fn);
	update_fn    = std::move(other.update_fn);
	present_fn   = std::move(other.present_fn);
	destruct_fn  = std::move(other.destruct_fn);
	handle       = std::move(other.handle);
	load_time    = std::move(other.load_time);
	other.handle = nullptr;
	return *this;
}

void Experiment::close(bool destruct)
{
	if (!handle) return;
	printf("closing module handle %s\n", filename.begin());

	if (destruct) {
		// in case any of the things stored in the settings have a
		// destructor or reference anything in the lib really, we
		// better call that before closing the library, otherwise the
		// destructor is gone as well.
		settings.clear();
		if (destruct_fn) destruct_fn();
	}

#if defined(linux) || defined(__APPLE__)
	dlclose(handle);
#elif defined(WIN32)
	FreeLibrary((HMODULE)handle);
#endif
	handle      = nullptr;
	update_fn   = nullptr;
	present_fn  = nullptr;
	destruct_fn = nullptr;
	init_fn     = nullptr;
}

void Experiment::init(App &               app,
                      GLFWwindow *        window,
                      RenderGraph::Graph &graph,
                      Renderer &          renderer,
                      const SceneConfig & cfg)
{
	printf("Init: %s\n", name.begin());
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

void Experiment::present(App &               app,
                         RenderGraph::Graph &graph,
                         Renderer &          renderer,
                         uint32_t            idx)
{
	if (present_fn) present_fn(app, graph, renderer, idx);
}

void Experiment::try_load()
{
	printf("try loading module %s\n", name.begin());
	void *new_handle{nullptr};
	uint64_t old_load_time = load_time;
#if defined(linux) || defined(__APPLE__)
	new_handle = dlopen(filename.begin(), RTLD_NOW | RTLD_GLOBAL);
	char *err = dlerror();
	if (err) {
		printf("ERROR could not load file because of:  %s\n", err);
		if(new_handle) dlclose(new_handle);
		return;
	}

	init_fn = (init_fn_t)dlsym(new_handle, "init");
	if (!init_fn) {
		if (new_handle) dlclose(new_handle);
		fprintf(stderr, "ERROR: couldn't load init function\n");
		assert(false);
		exit(EXIT_FAILURE);
	}
	update_fn   = (update_fn_t)dlsym(new_handle, "update");
	present_fn  = (present_fn_t)dlsym(new_handle, "present");
	destruct_fn = (destruct_fn_t)dlsym(new_handle, "destruct");

#elif defined(WIN32)
	// new_handle = LoadLibraryExA("e:\\projects\\mtstudio\\build\\modules\\Debug\\object_loading_experiment.dll", NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
	new_handle = LoadLibraryExA(filename.begin(), NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
	if (!new_handle) {
		DWORD err = GetLastError();

		// https://msdn.microsoft.com/en-us/library/ms680582%28VS.85%29.aspx
		LPVOID lpMsgBuf;

		FormatMessage(
			FORMAT_MESSAGE_ALLOCATE_BUFFER |
			FORMAT_MESSAGE_FROM_SYSTEM |
			FORMAT_MESSAGE_IGNORE_INSERTS,
			NULL,
			err,
			MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
			(LPTSTR) &lpMsgBuf,
			0, NULL );

		LPVOID lpDisplayBuf = (LPVOID)::LocalAlloc(LMEM_ZEROINIT,
			(::lstrlen((LPCTSTR)lpMsgBuf) + 40) * sizeof(TCHAR));

		StringCchPrintf((LPTSTR)lpDisplayBuf,
			::LocalSize(lpDisplayBuf) / sizeof(TCHAR),
			TEXT("Failed with error %d: %s"),
			err, lpMsgBuf);

		fprintf(stderr, "Couldn't load library %s: %s", filename.begin(), (LPCSTR)lpDisplayBuf);

		LocalFree(lpMsgBuf);
		LocalFree(lpDisplayBuf);

		return;
	}

	init_fn = (init_fn_t)GetProcAddress((HMODULE)new_handle, "init");
	update_fn = (update_fn_t)GetProcAddress((HMODULE)new_handle, "update");
	present_fn = (present_fn_t)GetProcAddress((HMODULE)new_handle, "present");
	destruct_fn =
	    (destruct_fn_t)GetProcAddress((HMODULE)new_handle, "destruct");
#endif
	if (!new_handle) return;

	load_time = last_written();
	if (load_time == old_load_time) {
#if defined(linux) || defined(__APPLE__)
		dlclose(new_handle);
#elif defined(WIN32)
		// TODO
#endif
	}

	handle = new_handle;
}

uint64_t Experiment::last_written()
{
	auto ftime = fs::last_write_time(filename.begin());
	return ftime.time_since_epoch().count();
}

bool Experiment::checkAndReload()
{
	if (!handle || load_time != last_written()) {
		printf("handle changed, need to reload\n");
		void *old_handle = handle;
		close(false);
		try_load();
		if (handle) {
			if (old_handle) {
				printf("successfully reloaded module\n");
				return true;
			} else {
				printf("successfully loaded module\n");
				return true;
			}
		}
	}
	return false;
}

extern "C" {

void load_experiments(App &              app,
                      Array<String> &    searchpaths,
                      const SceneConfig &cfg)
{
	for (const auto &name : cfg.experiment_files.list) {
		StringBuilder rgSearchPathBuilder;
		rgSearchPathBuilder.add("../projects/");
		rgSearchPathBuilder.add(name);
		rgSearchPathBuilder.add("/");
		searchpaths.add(rgSearchPathBuilder.build());
		rgSearchPathBuilder.add("rendergraphs/");
		String projectRGPath = rgSearchPathBuilder.build();
		searchpaths.add(projectRGPath);
		rgSearchPathBuilder.add("modules/");
		searchpaths.add(rgSearchPathBuilder.build());

#ifdef WIN32
		const char *lib_pref = "";
		const char *lib_ext  = ".dll";

		// needs full path and '\' separator to work
		// as per:
		// https://docs.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-loadlibraryexa
		String module_dir =
		    (std::filesystem::current_path().string() + "\\modules").c_str();

#ifndef MT_DLL_PATH_DEBUG_OR_RELEASE
#ifdef DEBUG
#define MT_DLL_PATH_DEBUG_OR_RELEASE "\\Debug\\"
#else
#define MT_DLL_PATH_DEBUG_OR_RELEASE "\\Release\\"
#endif
#endif
#else
		const char *lib_pref = "lib";
		const char *lib_ext  = ".so";

		String module_dir =  "./modules/";

#define MT_DLL_PATH_DEBUG_OR_RELEASE ""
#endif

		StringBuilder moduleFilenameBuilder;
		moduleFilenameBuilder.add(module_dir);
		moduleFilenameBuilder.add(MT_DLL_PATH_DEBUG_OR_RELEASE);
		moduleFilenameBuilder.add(lib_pref);
		moduleFilenameBuilder.add(name);
		moduleFilenameBuilder.add(lib_ext);

		String filename = moduleFilenameBuilder.build();

		if (fs::exists(filename.begin())) {
			if (!app.experiments.contains(name)) {
				app.experiments.insert(name, {name, filename});
			} else {
				fprintf(stderr, "WARNING: Module %s already loaded\n", name.begin());
				assert(false);
				exit(EXIT_FAILURE);
			}
		} else {
			if (!fs::exists(projectRGPath.begin())) {
				fprintf(
				    stderr,
				    "ERROR: \"%s\" is neither a library nor a valid path to a "
				    "project rendergraph folder. Does the project exist "
				    "and/or is the module compiled?\n(%s)\n",
				    name.begin(),
				    projectRGPath.begin());
				assert(false);
				exit(EXIT_FAILURE);
			}
		}
	}
}

void init_experiments(App &               app,
                      RenderGraph::Graph &graph,
                      Renderer &          renderer,
                      const SceneConfig & cfg)
{
	printf("\nInitializing Experiments ...\n\n");
	if (graph.bufferNodeMap.contains("scene_geometry/vp")) {
		auto &vpBufferNode = graph.getBufferNode("scene_geometry/vp");
		vpBufferNode.size  = sizeof(glm::mat4) * 2;
	}

	// TODO: figgure out which window to use KARL
	// default to main window
	for (auto &experiment : app.experiments.list) {
		experiment.init(app, app.pWindows[0], graph, renderer, cfg);
	}
	printf("\nDone Initializing Experiments\n\n");
}
}
