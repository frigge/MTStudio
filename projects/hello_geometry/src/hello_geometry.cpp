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

// The geometry data we're using for this task.
// This would not usually be located in static memory- that's sufficient here, however.
std::vector<glm::vec3> vertices = {{-0.573693 / 1.65, -0.129384, 0.0}, {-0.695699 / 1.65, -0.043087, 0.0}, {-0.721951 / 1.65, 0.065202, 0.0}, {-0.623506 / 1.65, 0.163647, 0.0}, {-0.626788 / 1.65, 0.590240, -0.0}, {-0.429898 / 1.65, 0.734626, -0.0}, {-0.013149 / 1.65, 0.757596, -0.0}, {0.436415 / 1.65, 0.672278, -0.0}, {0.672683 / 1.65, 0.429447, 0.0}, {0.744875 / 1.65, 0.104580, 0.0}, {0.731750 / 1.65, -0.331859, 0.0}, {0.623460 / 1.65, -0.545156, 0.0}, {0.367504 / 1.65, -0.682978, 0.0}, {0.187022 / 1.65, -0.682978, 0.0}, {0.085296 / 1.65, -0.614067, 0.0}, {-0.105031 / 1.65, -0.682978, 0.0}, {-0.229727 / 1.65, -0.682978, 0.0}, {-0.305202 / 1.65, -0.627193, 0.0}, {-0.420054 / 1.65, -0.630474, 0.0}, {-0.498810 / 1.65, -0.594378, 0.0}, {-0.639914 / 1.65, -0.541874, 0.0}, {-0.653040 / 1.65, -0.223569, 0.0}, {-0.679292 / 1.65, -0.167784, 0.0}, {-0.561158 / 1.65, -0.138251, 0.0}, {-0.567721 / 1.65, 0.076140, 0.0}, {-0.532171 / 1.65, 0.210135, 0.0}, {-0.562252 / 1.65, 0.469919, -0.0}, {-0.482949 / 1.65, 0.557426, -0.0}, {-0.261449 / 1.65, 0.612117, -0.0}, {-0.039948 / 1.65, 0.508203, -0.0}, {0.118658 / 1.65, 0.346863, 0.0}, {0.203429 / 1.65, 0.273030, 0.0}, {0.143269 / 1.65, 0.160912, 0.0}, {-0.313405 / 1.65, 0.035122, 0.0}, {-0.202540 / 1.65, -0.191952, 0.0}, {0.379370 / 1.65, -0.279091, 0.0}, {-0.677277 / 1.65, -0.474877, 0.0}, {-0.631149 / 1.65, -0.215489, 0.0}, {-0.166650 / 1.65, -0.170427, 0.0}, {0.047559 / 1.65, -0.108900, 0.0}, {0.241258 / 1.65, -0.168149, 0.0}, {-0.476569 / 1.65, -0.177264, 0.0}, {-0.360349 / 1.65, -0.202331, 0.0}, {-0.255524 / 1.65, -0.263859, 0.0}, {0.446351 / 1.65, -0.316271, 0.0}, {0.248094 / 1.65, -0.500855, 0.0}, {-0.048151 / 1.65, -0.525922, 0.0}, {-0.207669 / 1.65, -0.418818, 0.0}, {-0.296542 / 1.65, -0.525922, 0.0}, {-0.508472 / 1.65, -0.530480, 0.0}, {-0.556327 / 1.65, -0.489569, 0.0}, {-0.679964 / 1.65, -0.399741, 0.0}, {-0.632739 / 1.65, -0.254397, 0.0}, {-0.479915 / 1.65, -0.254397, 0.0}, {-0.432690 / 1.65, -0.399741, 0.0}, {-0.145297 / 1.65, -0.416489, 0.0}, {-0.175447 / 1.65, -0.266668, 0.0}, {-0.042276 / 1.65, -0.191696, 0.0}, {0.070178 / 1.65, -0.295182, 0.0}, {0.006508 / 1.65, -0.434111, 0.0}};
std::vector<uint32_t> indices = {46, 45, 14, 32, 9, 40, 5, 28, 27, 37, 22, 0, 41, 37, 23, 10, 11, 44, 11, 12, 45, 12, 13, 45, 13, 14, 45, 14, 15, 46, 15, 16, 46, 17, 18, 48, 18, 19, 49, 16, 17, 48, 46, 16, 48, 11, 45, 44, 44, 35, 10, 18, 49, 48, 19, 20, 49, 20, 36, 49, 48, 47, 46, 34, 23, 33, 23, 0, 24, 33, 23, 24, 0, 1, 24, 1, 2, 24, 2, 3, 24, 38, 34, 33, 39, 38, 33, 32, 31, 9, 31, 8, 9, 39, 33, 32, 10, 35, 9, 35, 40, 9, 40, 39, 32, 7, 8, 31, 31, 30, 7, 30, 29, 7, 5, 6, 28, 6, 7, 29, 28, 6, 29, 24, 3, 25, 3, 4, 26, 26, 25, 3, 4, 5, 27, 27, 26, 4, 37, 21, 22, 34, 43, 42, 34, 42, 23, 42, 41, 23, 37, 0, 23, 57, 59, 55, 52, 53, 54, 55, 56, 57, 57, 58, 59, 50, 51, 54, 51, 52, 54};

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
	auto & vertexBuffer = graph.getBufferNode("vertex_position");
	auto & indexBuffer = graph.getBufferNode("indices");

	// EXERCISE_TODO compute the space requirements of the vertex- and index data in bytes
	//      and update the BufferNodes' sizes accordingly. Note that mtstudio automatically
	//      allocates all relevant buffers after initialization, so you do not need to
	//      perform that step manually.

    //@EXERCISE delete this ==>
    vertexBuffer.size = sizeof(glm::vec3) * vertices.size();
	indexBuffer.size = sizeof(uint32_t) * indices.size();
	// until here <==
}

void uploadData(RenderGraph::Graph & graph) {
    auto & vertexBuffer = graph.getBufferNode("vertex_position");
    auto & indexBuffer = graph.getBufferNode("indices");

	// EXERISE_TODO gain access to the buffer's memory by mapping it, then copy
	//      the relevant data to device memory.

    //@EXERCISE delete this ==>
    {
        BufferMapper mapper(vertexBuffer.buffers[0]);
        std::memcpy(mapper.data, vertices.data(), vertexBuffer.size);
    }
    {
        BufferMapper mapper(indexBuffer.buffers[0]);
        std::memcpy(mapper.data, indices.data(), indexBuffer.size);
    }
	// until here <==
}

// Here the commands to choose the pipeline and then execute the
// chosen pipeline are recorded in a "CommandBuffer".  These
// CommandBuffers are later queued to be rendered by the framework in
// the order specified in the rendergraph file.
// Look for the methods in the definitions of the objects provided below.
void recordCommandBuffer(RenderGraph::Graph &graph,
                         Renderer &renderer,
                         uint32_t i) {

    uint32_t renderPassIdx = graph.renderPassNodeMap["forward"];
    RenderGraph::RenderPassNode &renderPassNode = graph.renderPassNodes[renderPassIdx];
    RenderPass &renderPass = renderer.passes[renderPassIdx];

    uint32_t pipelineIdx = renderPassNode.pipelines[0];
    RenderGraph::PipelineNode &pipelineNode = graph.pipelineNodes[pipelineIdx];
    GraphicsPipeline &graphicsPipeline = renderer.graphicsPipelines[pipelineIdx];

	auto cmd = renderPass.beginSubCommandBuffer(i);

    // EXERCISE_TODO Bind the corresponding graphics pipeline
    //@EXERCISE delete this ==>
    graphicsPipeline.bind(cmd, renderPass.width, renderPass.height);
    // until here <==

	// Next, bind and draw the geometry data
	for (auto assetIdx : pipelineNode.assets) {
		auto &assetNode = graph.assetNodes[assetIdx];

		// EXERCISE_TODO Bind the attribute data
		//@EXERCISE delete this ==>
		assetNode.bindAttributes(&graph, &renderer, i, cmd);
		// until here <==

		RenderGraph::BufferNode &indexBufferNode =
		    graph.bufferNodes[assetNode.indexBufferIdx];

		Buffer &indexBuffer = indexBufferNode.buffers[0];

		// EXERCISE_TODO Use the command buffer to draw the geometry.
		//@EXERCISE delete this ==>
		cmd.drawIndexed(indexBuffer.ref.size / sizeof(uint32_t), 1, 0, 0, 0);
		// until here <==
	}
	cmd.end();
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	// Lazy initialization - prepare everything AFTER init, but before the first frame is drawn.
	static bool initialized = false;
	if(!initialized) {
        initialized = true;

		// Upload the geometry data to the correct buffers
		uploadData(graph);

		// Record the commandbuffer for each element of the swapchain.
        for(uint32_t i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
			recordCommandBuffer(graph, renderer, i);
		}

	}
}
}
