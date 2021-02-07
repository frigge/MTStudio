#ifdef WIN32
#include <filesystem>
#else
#include <experimental/filesystem>
#endif

#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct
{
} settings;
}  // namespace

extern "C" {
void MT_DLL_EXPORT init(App &               app,
                        GLFWwindow *        window,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const SceneConfig & cfg);

void MT_DLL_EXPORT update(App &               app,
                          RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          uint32_t            idx,
                          float               delta);

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	static Array<uint64_t> time;
	if (time.empty()) {
		time.resize(graph.shaderNodes.size());
		std::memset(time.begin(), 0, sizeof(uint64_t) * time.size());
	}

	for(auto &pNode : graph.pipelineNodes) {
		for (const auto &shaderInfo : pNode.shaders) {
			auto &shaderNode = graph.shaderNodes[shaderInfo.idx];
			auto &filename   = shaderNode.byteCodeFileName;


			uint64_t newtime = 0;
		#ifdef WIN32
			namespace fs = std::filesystem;
		#else
			namespace fs = std::experimental::filesystem;
		#endif
			try {
				auto ftime = fs::last_write_time(filename.begin());
				newtime = ftime.time_since_epoch().count();
			} catch (fs::filesystem_error &e) {
				printf("could not read shader file modify date\n");
			}

			if (newtime < time[shaderInfo.idx]) {
				time[shaderInfo.idx] = newtime;
				//...
			}
		}
	}
}
}
