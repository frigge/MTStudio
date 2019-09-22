#include "scene_config.h"

void uploadScene(RenderGraph::Graph &graph,
                 Renderer &          renderer,
                 const std::string & scene)
{
	auto &assetNode = graph.getAssetNode("scene");
	if (!scene.empty()) assetNode.objects = geometryloader::load(scene);

	auto &posNode    = graph.getVertexAttributeNode("position");
	auto &normalNode = graph.getVertexAttributeNode("normal");
	auto &uvNode     = graph.getVertexAttributeNode("uv");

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
	    posNode.buffer);

	RenderGraph::AssetNode::uploadData(
	    &renderer,
	    assetNode.objects.meshData.perVertex.normals,
	    normalNode.buffer);

	RenderGraph::AssetNode::uploadData(
	    &renderer, assetNode.objects.meshData.perVertex.uvs, uvNode.buffer);
}
