#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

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
	auto & geomBuffer = graph.getBufferNode("vertices");
	auto & indexBuffer = graph.getBufferNode("indices");

	geomBuffer.size = sizeof(glm::vec3) * 3;
	indexBuffer.size = sizeof(uint32_t) * 3;
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	static bool uploadedData = false;
	if(!uploadedData) {

		// Scale factor so we've got equal side-lengths
        glm::vec3 scale = glm::vec3(float(renderer.ctx.swapchain.height) / float(renderer.ctx.swapchain.width), 1, 1) * 0.5f;

        glm::vec3 vertices[3] = { glm::vec3(0, 1,0) * scale,
                                         glm::vec3(0.866, -0.5, 0) * scale,
		                                glm::vec3(-0.866, -0.5, 0) * scale};
        uint32_t indices[3] = {0,1,2};

        auto & vertexBuffer = graph.getBufferNode("vertices");
        auto & indexBuffer = graph.getBufferNode("indices");
        {
            BufferMapper mapper(vertexBuffer.buffers[0]);
            std::memcpy(mapper.data, vertices, vertexBuffer.size);
        }
        {
            BufferMapper mapper(indexBuffer.buffers[0]);
            std::memcpy(mapper.data, indices, indexBuffer.size);
        }
	}
}
}
