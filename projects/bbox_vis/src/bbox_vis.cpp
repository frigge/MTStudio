#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"
#include <glm/fwd.hpp>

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
	auto &bboxAssetNode = graph.getAssetNode("bbox_geometry");
	auto &vertexAttribNode =
	    graph.vertexAttributeNodes.sub(bboxAssetNode.vertexAttributes[0]);
	auto &posBufferNode = graph.bufferNodes[vertexAttribNode.bufferIdx];
	auto &transformationNode =
	    graph.getBufferNode("scene_geometry/transformations");

	auto &indexBufferNode = graph.bufferNodes[bboxAssetNode.indexBufferIdx];
	posBufferNode.size = sizeof(glm::vec3) * 8;

	indexBufferNode.size = 24 * sizeof(uint32_t);

	bboxAssetNode.createGeometryBuffers(&graph, &renderer);

	Array<glm::vec3> positions;
	Array<uint32_t>  indices;

	positions.add({-1, -1, -1});
	positions.add({1, -1, -1});
	positions.add({1, 1, -1});
	positions.add({-1, 1, -1});

	positions.add({-1, -1, 1});
	positions.add({1, -1, 1});
	positions.add({1, 1, 1});
	positions.add({-1, 1, 1});

	// edge indices
	indices.add(0); indices.add(1);
	indices.add(1); indices.add(2);
	indices.add(2); indices.add(3);
	indices.add(3); indices.add(0);

	indices.add(4); indices.add(5);
	indices.add(5); indices.add(6);
	indices.add(6); indices.add(7);
	indices.add(7); indices.add(4);

	indices.add(0); indices.add(4);
	indices.add(1); indices.add(5);
	indices.add(2); indices.add(6);
	indices.add(3); indices.add(7);

	// triangle indices
	//front
	// indices.add(0); indices.add(1); indices.add(2);
	// indices.add(2); indices.add(3); indices.add(0);

	// //back
	// indices.add(6); indices.add(5); indices.add(4);
	// indices.add(4); indices.add(7); indices.add(6);

	// //bottom
	// indices.add(1); indices.add(0); indices.add(4);
	// indices.add(4); indices.add(5); indices.add(1);

	// //top
	// indices.add(3); indices.add(2); indices.add(6);
	// indices.add(6); indices.add(7); indices.add(3);

	// //left 1 5 6 2
	// indices.add(1); indices.add(5); indices.add(6);
	// indices.add(6); indices.add(2); indices.add(1);

	// //right 0 3 7 4
	// indices.add(0); indices.add(3); indices.add(7); 
	// indices.add(7); indices.add(4); indices.add(0);

	auto &sceneAssetNode = graph.getAssetNode("scene_geometry/scene");
	bboxAssetNode.objectCount = sceneAssetNode.objectCount;
	Array<BBox> &boundingBoxes =
	    sceneAssetNode.objects.meshData.perMesh.boundingBoxes;

	auto &boundingBoxBufferNode = graph.getBufferNode("bounding_boxes");
	boundingBoxBufferNode.size =
	    sizeof(uint32_t) + boundingBoxes.size() * sizeof(BBox);
	boundingBoxBufferNode.create(&graph, &renderer);

	{
		BufferMapper mapped(boundingBoxBufferNode.buffers[0]);
		*((uint32_t *)mapped.data) = boundingBoxes.size();
		std::memcpy(((char *)mapped.data) + sizeof(uint32_t),
		            boundingBoxes.begin(),
		            boundingBoxes.size() * sizeof(BBox));
	}

	size_t posSize     = positions.size() * sizeof(glm::vec3);
	size_t indicesSize = indices.size() * sizeof(uint32_t);


	{
		Buffer posStagingBuffer(VmaVulkanAllocation{renderer.ctx.vma_allocator},
		                        posSize,
		                        vk::BufferUsageFlagBits::eTransferSrc,
		                        HostVisible::flags);
		Buffer indexStagingBuffer(
		    VmaVulkanAllocation{renderer.ctx.vma_allocator},
		    indicesSize,
		    vk::BufferUsageFlagBits::eTransferSrc,
		    HostVisible::flags);
		{
			BufferMapper mapper(posStagingBuffer);
			std::memcpy(mapper.data, positions.begin(), posSize);
		}

		{
			BufferMapper mapper(indexStagingBuffer);
			std::memcpy((char *)mapper.data, indices.begin(), indicesSize);
		}

		OneShotCommandBuffer cmd{renderer.ctx.dev,
		                         renderer.ctx.commandPool,
		                         renderer.ctx.graphicsQueue};
		VkBufferCopy copy = {};
		copy.size = posSize;
		assert(posStagingBuffer.ref.vkbuffer);
		assert(posBufferNode.buffers[0].ref.vkbuffer);
		assert(indexStagingBuffer.ref.vkbuffer);
		assert(indexBufferNode.buffers[0].ref.vkbuffer);
		vkCmdCopyBuffer(cmd.cmd,
		                posStagingBuffer.ref.vkbuffer,
		                posBufferNode.buffers[0].ref.vkbuffer,
						1,
		                &copy);

		copy.size = indicesSize;
		vkCmdCopyBuffer(cmd.cmd,
		                indexStagingBuffer.ref.vkbuffer,
		                indexBufferNode.buffers[0].ref.vkbuffer,
		                1,
		                &copy);
	}
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
}
}
