#include "scene_config.h"

void uploadScene(RenderGraph::Graph &       graph,
                 Renderer &                 renderer,
                 RenderGraph::PipelineNode *pipelineNode,
                 const std::string &        scene)
{
	auto &assetNode = graph.getAssetNode("scene");
	if (!scene.empty()) assetNode.objects = geometryloader::load(scene);

	auto &posNode    = graph.getVertexAttributeNode("position");
	auto &normalNode = graph.getVertexAttributeNode("normal");
	auto &uvNode     = graph.getVertexAttributeNode("uv");

	auto &posBuffer    = graph.bufferNodes[posNode.bufferIdx];
	auto &normalBuffer = graph.bufferNodes[normalNode.bufferIdx];
	auto &uvBuffer     = graph.bufferNodes[uvNode.bufferIdx];

	posNode.size = sizeof(glm::vec3) *
	               assetNode.objects.meshData.perVertex.positions.size();
	normalNode.size =
	    sizeof(glm::vec3) * assetNode.objects.meshData.perVertex.normals.size();
	uvNode.size =
	    sizeof(glm::vec2) * assetNode.objects.meshData.perVertex.uvs.size();

	assetNode.createGeometryBuffers(&graph, &renderer);

	RenderGraph::AssetNode::uploadData(
	    &renderer,
	    assetNode.objects.meshData.perVertex.positions,
	    posBuffer.buffers[0]);

	RenderGraph::AssetNode::uploadData(
	    &renderer,
	    assetNode.objects.meshData.perVertex.normals,
	    normalBuffer.buffers[0]);

	auto &indexBufferNode = graph.bufferNodes[assetNode.indexBufferIdx];

	// TODO wrap creation similar to ImageNode::createImage and
	// ImageNode::createImagePerSwapchainImage
	indexBufferNode.buffers.push_back(
	    Buffer(VmaVulkanAllocator{renderer.ctx.vma_allocator},
	           assetNode.objects.meshData.perTriangle.indices.size() *
	               sizeof(uint32_t),
	           vk::BufferUsageFlags(indexBufferNode.usage),
	           GPUVisible::flags));
	indexBufferNode.bufferRefs.push_back(indexBufferNode.buffers.back().ref);
	indexBufferNode.bufferRefs.push_back(indexBufferNode.buffers.back().ref);

	RenderGraph::AssetNode::uploadData(
	    &renderer,
	    assetNode.objects.meshData.perTriangle.indices,
	    indexBufferNode.buffers[0]);

	RenderGraph::AssetNode::uploadData(&renderer,
	                                   assetNode.objects.meshData.perVertex.uvs,
	                                   uvBuffer.buffers[0]);

	auto &pipeline = renderer.graphicsPipelines[pipelineNode->idx];
	auto &descriptorSet = renderer.descriptorSets[pipelineNode->descriptorSets[0]];
	if (!assetNode.albedoViews.empty())
		descriptorSet.addTextureBinding(renderer.ctx,
		                                assetNode.albedoViews,
		                                vk::ShaderStageFlagBits::eAllGraphics);

	if (!assetNode.specularViews.empty())
		descriptorSet.addTextureBinding(renderer.ctx,
		                                assetNode.specularViews,
		                                vk::ShaderStageFlagBits::eAllGraphics);

	if (!assetNode.txIndicesBufferRefs.empty())
		descriptorSet.addUniformBufferBinding(
		    renderer.ctx,
		    assetNode.txIndicesBufferRefs,
		    vk::ShaderStageFlagBits::eAllGraphics);
}
