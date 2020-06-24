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
	app.commonGPUState.numLights = 4;
	app.update_callbacks.push_back([&app](RenderGraph::Graph &graph,
	                                  Renderer &          renderer,
	                                  uint32_t            i,
	                                  float               delta) {
		if (graph.bufferNodeMap.contains("lights")) {
			auto &       lightBufferNode = graph.getBufferNode("lights");
			BufferMapper mapper(renderer.ctx.dev, lightBufferNode.buffers[0]);

			auto *data  = (PointLight *)mapper.data;
			static float phase = 0;
			phase += delta * 2.f * PI * .01f;
			phase = fmodf(phase, 2.f * PI);
			data[1].pos   = glm::vec4(sin(phase) * 20, cos(phase) * 20, 0, 1.f);
			data[1].color = glm::vec4(glm::vec3(abs(sin(phase * .2f)), abs(cos(phase * .2f)), 1.f), 1);
			data[2].pos   = glm::vec4(0, sin(phase) * 20, cos(phase) * 20, 1.f);
			data[2].color = glm::vec4(glm::vec3(.0), 1);

			data[3].pos   = glm::vec4(sin(phase) * 20, 10, cos(phase) * 20, 1.f);
			data[3].color = glm::vec4(glm::vec3(.5), 1);
		}
	});
}

extern "C" {
void MT_DLL_EXPORT init(App &               app,
                        GLFWwindow *        window,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const SceneConfig & cfg);

void MT_DLL_EXPORT update(RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          uint32_t            idx,
                          float               delta);

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)
{
	init_forward_rendering(app, window, graph, renderer, cfg);
}

void update(RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
}
}
