#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

//@EXERCISE_FN 06
void init_forward_rendering(App &               app,
                            GLFWwindow *        window,
                            RenderGraph::Graph &graph,
                            Renderer &          renderer,
                            const SceneConfig & cfg)
{
	loadScene(graph, renderer, "scene_geometry", "scene", cfg.geometry_file);
	//The lights buffer is filled with enough space for MAX_LIGHTS lights
	//here we can specify how many light sources we want. Make sure to stay below MAX_LIGHTS + 1.
	//This value is passed to the shader as 'commonState.numLights'.
	app.commonGPUState.numLights = 1;
	app.update_callbacks.push_back([](RenderGraph::Graph &graph,
	                                  Renderer &          renderer,
	                                  uint32_t            i,
	                                  float               delta) {
		auto &       lightBufferNode = graph.getBufferNode("lights");
		BufferMapper mapper(renderer.ctx.dev, lightBufferNode.buffers[0]);

		auto *data = (PointLight *)mapper.data;
		// This is called every frame. 'delta' is the time the last frame took in seconds.
		// TODO do something nice with the light sources :).
		//@EXERCISE
		data[0].pos   = glm::vec4(20, 20, 0, 1.f);
		data[0].color = glm::vec4(10, 10, 10, 1);
		//<==
	});
}

extern "C" {
void MT_DLL_EXPORT init(App &               app,
                        GLFWwindow *        window,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const SceneConfig & cfg);

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)
{
	init_forward_rendering(app, window, graph, renderer, cfg);
}
}
