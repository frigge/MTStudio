#include "scene_config.h"

#define MAX_TEXTURES 256
struct TextureIndices
{
	uint32_t albedo[MAX_TEXTURES];
	uint32_t specular[MAX_TEXTURES];
};

void initTextures(RenderGraph::Graph &     graph,
                  Renderer &               renderer,
                  RenderGraph::AssetNode & assetNode,
                  RenderGraph::ImageNode & albedoTexturesNode,
                  RenderGraph::ImageNode & specularTexturesNode,
                  RenderGraph::BufferNode &txIndicesBufferNode)
{
	TextureIndices textureIndices;
	std::memset(&textureIndices, ~0, sizeof(TextureIndices));

	auto  objCnt = assetNode.objects.meshData.perObject.firstIndex.size();
	std::vector<uint32_t> material_to_object_mapping(objCnt);
	std::memset(material_to_object_mapping.data(),
	            0,
	            sizeof(uint32_t) * material_to_object_mapping.size());

	for (int i = 0; i < objCnt; ++i) {
		auto matIdx =
		    assetNode.objects.meshData.perTriangle
		        .materials[assetNode.objects.meshData.perObject.firstIndex[i] /
		                   3];

		if (matIdx < material_to_object_mapping.size())
			material_to_object_mapping[matIdx] = i;
	}

	uint32_t i = 0;
	for (const auto &tx : assetNode.objects.textures) {
		auto objIdx = material_to_object_mapping[i];
		if (!tx.albedo.empty()) {
			Texture    host_tx(tx.albedo.c_str());
			uint32_t firstIdx = albedoTexturesNode.idx[0];
			auto &image = graph.imageStore[firstIdx + i];
			RenderGraph::uploadTexture(&renderer, host_tx, image);
			textureIndices.albedo[objIdx] = i;
		}
		if (!tx.specular.empty()) {
			Texture    host_tx(tx.specular.c_str());
			uint32_t firstIdx = specularTexturesNode.idx[0];
			auto &image = graph.imageStore[firstIdx + i];
			RenderGraph::uploadTexture(&renderer, host_tx, image);
			textureIndices.specular[objIdx] = i;
		}
		++i;
	}

	txIndicesBufferNode.size = sizeof(TextureIndices);
	txIndicesBufferNode.create(&renderer);
	{
		BufferMapper mapper(*renderer.ctx.dev, txIndicesBufferNode.buffers[0]);
		std::memcpy(mapper.data, &textureIndices, sizeof(TextureIndices));
	}
}

void loadScene(RenderGraph::Graph &    graph,
               Renderer &              renderer,
               const char *            modulePath,
               const char *            assetNodeName,
               const std::string &     filename)
{
	String str;
	str.format("%s/%s", modulePath, assetNodeName);
	auto &assetNode = graph.getAssetNode(str.begin());
	if (!filename.empty()) assetNode.objects = geometryloader::load(filename, false);

	memset(str.begin(), '\0', str.capacity());
	str.format("%s/position", modulePath);
	auto &posNode = graph.getVertexAttributeNode(str.begin());
	memset(str.begin(), '\0', str.capacity());
	str.format("%s/normal", modulePath);
	auto &normalNode = graph.getVertexAttributeNode(str.begin());
	memset(str.begin(), '\0', str.capacity());
	str.format("%s/uv", modulePath);
	auto &uvNode = graph.getVertexAttributeNode(str.begin());
	memset(str.begin(), '\0', str.capacity());
	str.format("%s/transformations", modulePath);
	auto &transformationNode = graph.getBufferNode(str.begin());
	auto  objCnt = assetNode.objects.meshData.perObject.firstIndex.size();
	transformationNode.size = sizeof(glm::mat4) * objCnt;
	transformationNode.create(&renderer);

	if (transformationNode.buffers.size() > 0){
		BufferMapper mapper(*renderer.ctx.dev, transformationNode.buffers[0]);
		auto *data = (glm::mat4*)mapper.data;
		for (uint32_t i = 0; i < objCnt; ++i) {
			// data[i] = glm::mat4(1);
			data[i] = assetNode.objects.meshData.perObject.transformations[i];
		}
	}
	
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

	initTextures(graph,
	             renderer,
	             assetNode,
	             graph.getImageNode("albedo_textures"),
	             graph.getImageNode("specular_textures"),
				 graph.getBufferNode("texture_indices"));
}

void updateCameraBuffer(RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const char *        vpBufferNodeName,
                        const Camera &      cam,
                        uint32_t            idx)
{
	const auto &device = renderer.ctx;

	struct
	{
		glm::mat4 view;
		glm::mat4 proj;
	} ubo = {};

	ubo.view = glm::inverse(cam.model);
	ubo.proj = glm::perspective(
	    glm::radians(cam.fov), cam.res.x / float(cam.res.y), 0.1f, 100.f);

	ubo.proj[1][1] *= -1.f;

	{
		auto &uboNode = graph.getBufferNode(vpBufferNodeName);
		auto device = *renderer.ctx.dev;
		BufferMapper mapper(device, uboNode.buffers[idx]);
		std::memcpy(mapper.data, &ubo, sizeof(ubo));
	}
}

void downloadImage(const Renderer &renderer, Image &img, void *dst, size_t size)
{
	Buffer stagingBuffer(VmaVulkanAllocator{renderer.ctx.vma_allocator},
	                     size,
	                     vk::BufferUsageFlagBits::eTransferDst,
	                     Buffer::host_visible_flags);

	{
		OneShotCommandBuffer cmd{*renderer.ctx.dev,
		                         *renderer.ctx.commandPool,
		                         renderer.ctx.graphicsQueue};
		auto                 prev_layout = img.layout;
		img.setLayout(cmd.cmd, vk::ImageLayout::eTransferSrcOptimal);

		vk::BufferImageCopy copyRegion;
		copyRegion.setBufferOffset(0)
		    .setImageExtent({img.width, img.height, 1})
		    .imageSubresource.setAspectMask(vk::ImageAspectFlagBits::eColor)
		    .setLayerCount(1);

		cmd.cmd.copyImageToBuffer(
		    img.image, img.layout, stagingBuffer.ref.vkbuffer, {copyRegion});

		img.setLayout(cmd.cmd, prev_layout);
	}
	{
		BufferMapper mapper(*renderer.ctx.dev, stagingBuffer);
		std::memcpy(dst, mapper.data, stagingBuffer.info.size);
	}
}

