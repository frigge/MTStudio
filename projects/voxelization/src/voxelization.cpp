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
	app.default_output = "output_position";
	auto &voxel_cam_buffer = graph.getBufferNode("voxel_cam");
	voxel_cam_buffer.size = sizeof(glm::mat4) * 2;
	voxel_cam_buffer.create(&graph, &renderer);

	auto &assetNode = graph.getAssetNode("scene_geometry/scene");
	BBox sceneBBox;
	for (const auto &objBBox : assetNode.objects.meshData.perMesh.boundingBoxes) {
		sceneBBox |= objBBox;
	}

	for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
		BufferMapper mapper(voxel_cam_buffer.buffers[i]);
		glm::mat4 proj = glm::mat4(1);

		proj = glm::ortho(sceneBBox.bbmin.x,
		                  sceneBBox.bbmax.x,
		                  sceneBBox.bbmax.y,
		                  sceneBBox.bbmin.y,
		                  sceneBBox.bbmin.z,
		                  sceneBBox.bbmax.z);
		// Vec3f size = sceneBBox.bbmax - sceneBBox.bbmin;
		// Vec3f scale = 1.f / size;
		// Vec3f center = sceneBBox.bbmin + size * 0.5f;
		// glm::mat4 proj =
		//     glm::inverse(glm::mat4(glm::vec4(size.x, 0, 0, 0),
		//                            glm::vec4(0, size.y * -1.f, 0, 0),
		//                            glm::vec4(0, 0, size.z, 0),
		//                            glm::vec4(center.x, center.y, center.z,
		//                            1)));
		glm::mat4 view = glm::mat4(1);

		std::memcpy(mapper.data, &view, sizeof(glm::mat4));
		std::memcpy(&((glm::mat4*)mapper.data)[1], &proj, sizeof(glm::mat4));
	}

	auto &imgNode = graph.getImageNode("position");
	graph.getBufferNode("voxel_pos").size =
	    imgNode.width * imgNode.height * sizeof(glm::vec3);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
}
}
