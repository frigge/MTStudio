#include "scene_config.h"

void loadScene(RenderGraph::Graph &       graph,
               Renderer &                 renderer,
               RenderGraph::PipelineNode *pipelineNode,
               const std::string &        scene)
{
	auto &assetNode = graph.getAssetNode("scene_geometry/scene");
	if (!scene.empty()) assetNode.objects = geometryloader::load(scene);

	auto &posNode    = graph.getVertexAttributeNode("scene_geometry/position");
	auto &normalNode = graph.getVertexAttributeNode("scene_geometry/normal");
	auto &uvNode     = graph.getVertexAttributeNode("scene_geometry/uv");

	auto &posBufferNode    = graph.bufferNodes[posNode.bufferIdx];
	auto &normalBufferNode = graph.bufferNodes[normalNode.bufferIdx];
	auto &uvBufferNode     = graph.bufferNodes[uvNode.bufferIdx];
	auto &indexBufferNode  = graph.bufferNodes[assetNode.indexBufferIdx];

	posBufferNode.size = sizeof(glm::vec3) *
	                     assetNode.objects.meshData.perVertex.positions.size();
	normalBufferNode.size =
	    sizeof(glm::vec3) * assetNode.objects.meshData.perVertex.normals.size();
	uvBufferNode.size =
	    sizeof(glm::vec2) * assetNode.objects.meshData.perVertex.uvs.size();

	indexBufferNode.size =
	    assetNode.objects.meshData.perTriangle.indices.size() *
	    sizeof(uint32_t);

	assetNode.createGeometryBuffers(&graph, &renderer);

	RenderGraph::AssetNode::uploadData(
	    &renderer,
	    assetNode.objects.meshData.perVertex.positions,
	    posBufferNode.buffers[0]);

	RenderGraph::AssetNode::uploadData(
	    &renderer,
	    assetNode.objects.meshData.perVertex.normals,
	    normalBufferNode.buffers[0]);

	RenderGraph::AssetNode::uploadData(&renderer,
	                                   assetNode.objects.meshData.perVertex.uvs,
	                                   uvBufferNode.buffers[0]);

	RenderGraph::AssetNode::uploadData(
	    &renderer,
	    assetNode.objects.meshData.perTriangle.indices,
	    indexBufferNode.buffers[0]);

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
