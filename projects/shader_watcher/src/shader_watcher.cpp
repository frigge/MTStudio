#include <filesystem>

#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
uint64_t last_written(const char *filename)
{
	namespace fs = std::filesystem;
	try {
		auto ftime = fs::last_write_time(filename);
		return ftime.time_since_epoch().count();
	} catch (fs::filesystem_error &e) {
		printf("could not read file modify date\n");
		return 0;
	}
}
}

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
	static Array<uint64_t> shaderAge;
	if (shaderAge.empty()) {
		shaderAge.resize(graph.shaderNodes.size());
		for (int i = 0; i < shaderAge.size(); ++i) {
			shaderAge[i] =
			    last_written(graph.shaderNodes[i].byteCodeFileName.begin());
		}
	}

	for (uint32_t rpNodeIdx = 0; rpNodeIdx < graph.renderPassNodes.size(); ++rpNodeIdx) {
        auto &rpNode = graph.renderPassNodes[rpNodeIdx];
		for (auto pNodeIdx : rpNode.pipelines) {
			auto &pNode = graph.pipelineNodes[pNodeIdx];
			for (auto &shaderInfo : pNode.shaders) {
				auto &   shaderNode = graph.shaderNodes[shaderInfo.idx];
				uint64_t age =
				    last_written(shaderNode.byteCodeFileName.begin());
				if (age > shaderAge[shaderInfo.idx]) {
					printf("shader %s has changed\n",
					       shaderNode.byteCodeFileName.begin());
					shaderAge[shaderInfo.idx] = age;

					renderer.ctx.dev.waitIdle();
					app.reset = true;
					shaderNode.init(&renderer);
					pNode.create(&graph, &renderer);

                    { // Mark the RenderPass as uninitialized.
                        auto &pipelinesModule = app.experiments[app.experimentMap["pipelines"]];
                        auto &initialized = cast<Array<bool>>(pipelinesModule.settings[0]);
                        initialized[rpNodeIdx] = false;
                    }
				}
			}
		}
	}
}
}
