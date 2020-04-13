#include "scene_config.h"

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

	// auto &descriptorSet = renderer.descriptorSets[pipelineNode->descriptorSets[0]];
	// if (!assetNode.albedoViews.empty())
	// 	descriptorSet.addTextureBinding(renderer.ctx,
	// 	                                assetNode.albedoViews,
	// 	                                vk::ShaderStageFlagBits::eAllGraphics);

	// if (!assetNode.specularViews.empty())
	// 	descriptorSet.addTextureBinding(renderer.ctx,
	// 	                                assetNode.specularViews,
	// 	                                vk::ShaderStageFlagBits::eAllGraphics);

	// if (!assetNode.txIndicesBufferRefs.empty())
	// 	descriptorSet.addUniformBufferBinding(
	// 	    renderer.ctx,
	// 	    assetNode.txIndicesBufferRefs,
	// 	    vk::ShaderStageFlagBits::eAllGraphics);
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

vk::ImageView loadTexture(Renderer *          renderer,
                          const std::string & filepath,
                          std::vector<Image> &texture_storage)
{
	Texture    tx(filepath.c_str());
	vk::Format format = (vk::Format)tx.format();

	texture_storage.emplace_back(
	    renderer->ctx.vma_allocator,
	    *renderer->ctx.dev,
	    tx.width(),
	    tx.height(),
		1,
	    tx.levels(),
	    format,
	    vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferDst,
	    vk::ImageAspectFlagBits::eColor);

	RenderGraph::uploadTexture(renderer, tx, texture_storage.back());

	return texture_storage.back().view;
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

// void initTextures(RenderGraph::Graph *graph, Renderer *renderer)
// {
// 	if (objects.meshData.perObject.names.size() <= 1) return;

// 	uint32_t i = 0;
// 	for (const auto &tx : objects.textures) {
// 		auto objIdx = material_to_object_mapping[i];
// 		if (!tx.albedo.empty()) {
// 			auto albedo = loadTexture(renderer, tx.albedo, graph->imageStore);
// 			albedoViews.push_back(albedo);
// 			textureIndices.albedo[objIdx] = i;
// 		}
// 		if (!tx.specular.empty()) {
// 			auto specular = loadTexture(renderer, tx.specular, graph->imageStore);
// 			specularViews.push_back(specular);
// 			textureIndices.specular[objIdx] = i;
// 		}
// 		++i;
// 	}
// 	if (albedoViews.empty() && specularViews.empty()) return;
// 	auto lastAlbedoView   = albedoViews.back();
// 	auto lastSpecularView = specularViews.back();

// 	// fill up views so that we have the expected amount of descriptors
// 	auto nalbedoViews   = albedoViews.size();
// 	auto nspecularViews = specularViews.size();
// 	for (int i = 0; i < (MAX_TEXTURES - nalbedoViews); ++i) {
// 		albedoViews.push_back(lastAlbedoView);
// 	}

// 	for (int i = 0; i < (MAX_TEXTURES - nspecularViews); ++i) {
// 		specularViews.push_back(lastSpecularView);
// 	}

// 	for (size_t i = 0; i < renderer->ctx.swapchain.images.size() - 1; ++i) {
// 		for (size_t j = 0; j < MAX_TEXTURES; ++j) {
// 			albedoViews.push_back(albedoViews[j]);
// 			specularViews.push_back(specularViews[j]);
// 		}
// 	}

// 	if (!objects.textures.empty()) {
// 		txIndicesBuffer =
// 		    UniformBuffer(VmaVulkanAllocator{renderer->ctx.vma_allocator},
// 		                  sizeof(textureIndices));

// 		for (size_t i = 0; i < renderer->ctx.swapchain.images.size();
// 		     ++i) {
// 			txIndicesBufferRefs.push_back(txIndicesBuffer.ref);
// 		}
// 	}

// 	{
// 		auto device = *renderer->ctx.dev;

// 		BufferMapper mapper(device, txIndicesBuffer);
// 		std::memcpy(mapper.data, &textureIndices, sizeof(TextureIndices));
// 	}
// }
