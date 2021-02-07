#include "glm_include.h"
#include "scene_config.h"

// TODO texture index fix
void initTextures(RenderGraph::Graph &     graph,
                  Renderer &               renderer,
                  RenderGraph::AssetNode & assetNode,
                  RenderGraph::ImageNode & albedoTexturesNode,
                  RenderGraph::ImageNode & specularTexturesNode,
                  RenderGraph::BufferNode &txIndicesBufferNode)
{
	auto  objCnt = assetNode.objects.meshData.perMesh.firstIndex.size();

	struct TextureIdx
	{
		uint32_t albedo;
		uint32_t specular;
	};
	Array<TextureIdx> textureIndices;
	textureIndices.resize(objCnt);
	std::memset(
	    textureIndices.begin(), ~0u, sizeof(TextureIdx) * textureIndices.size());

	Array<Array<uint32_t>> materialToObjectMapping;
	materialToObjectMapping.resize(assetNode.objects.textures.size());

	for (int i = 0; i < objCnt; ++i) {
		auto matIdx =
		    assetNode.objects.meshData.perTriangle
		        .materials[assetNode.objects.meshData.perMesh.firstIndex[i] /
		                   3];

		if (matIdx < materialToObjectMapping.size())
			materialToObjectMapping[matIdx].add(i);
	}

	for (int i = 0; i < renderer.MAX_FRAMES_IN_FLIGHT; ++i) {
		albedoTexturesNode.idx.add(graph.imageStore.size());
	}

	uint32_t imageStoreSize = graph.imageStore.size();
	for (uint32_t i = 0; i < assetNode.objects.textures.size(); ++i) {
		const auto &tx     = assetNode.objects.textures[i];
		if (!tx.albedo.empty()) {
			Texture host_tx;
			host_tx.load(tx.albedo.c_str());
			graph.imageStore.add(Image(renderer.ctx.vma_allocator,
			                           renderer.ctx.dev,
			                           host_tx.width(),
			                           host_tx.height(),
			                           1,
			                           host_tx.levels(),
			                           (vk::Format)host_tx.format(),
			                           vk::ImageUsageFlagBits::eSampled |
			                               vk::ImageUsageFlagBits::eTransferDst,
			                           vk::ImageAspectFlagBits::eColor));
#ifdef DEBUG
			String debugName;
			debugName.format(
			    "%s%i",
			    albedoTexturesNode.name.begin(),
			    graph.imageStore.size() - albedoTexturesNode.idx[0]);
			vk::DebugUtilsObjectNameInfoEXT objectNameInfo(
			    vk::ObjectType::eImage,
			    (uint64_t)VkImage(graph.imageStore.last().image),
			    albedoTexturesNode.name.begin());
			renderer.ctx.dev.setDebugUtilsObjectNameEXT(objectNameInfo,
			                                             renderer.ctx.dldi);
#endif
			uint32_t firstIdx = albedoTexturesNode.idx[0];
			auto &   image    = graph.imageStore.last();
			RenderGraph::uploadTexture(&renderer, host_tx, image);
			for (uint32_t objIdx : materialToObjectMapping[i]) {
				textureIndices[objIdx].albedo =
				    graph.imageStore.size() - firstIdx - 1;
			}
		}
	}
	if (graph.imageStore.size() == imageStoreSize) {
		graph.imageStore.add(Image(renderer.ctx.vma_allocator,
		                           renderer.ctx.dev,
		                           2,
		                           2,
		                           1,
		                           1,
		                           vk::Format::eR8G8B8A8Unorm,
		                           vk::ImageUsageFlagBits::eSampled |
		                               vk::ImageUsageFlagBits::eTransferDst,
		                           vk::ImageAspectFlagBits::eColor));
		imageStoreSize++;
	}

	// for (int i = 0; i < renderer.MAX_FRAMES_IN_FLIGHT; ++i) {
	// 	for (int j = 0; j < albedoTexturesNode.array_size; ++j) {
	// 		uint32_t imageIdx = std::min(uint32_t(graph.imageStore.size() - 1),
	// 		                             albedoTexturesNode.idx[0] + j);
	// 		if (imageIdx < graph.imageStore.size())
	// 			albedoTexturesNode.views.push_back(graph.imageStore[imageIdx].view);
	// 	}
	// }

	for (int i = 0; i < renderer.MAX_FRAMES_IN_FLIGHT; ++i) {
		specularTexturesNode.idx.add(graph.imageStore.size());
	}
    for (uint32_t i = 0; i < assetNode.objects.textures.size(); ++i) {
	    const auto &tx     = assetNode.objects.textures[i];
	    if (!tx.specular.empty()) {
		    Texture host_tx;
			host_tx.load(tx.specular.c_str());
		    graph.imageStore.add(Image(renderer.ctx.vma_allocator,
		                               renderer.ctx.dev,
		                               host_tx.width(),
		                               host_tx.height(),
		                               1,
		                               host_tx.levels(),
		                               (vk::Format)host_tx.format(),
		                               vk::ImageUsageFlagBits::eSampled |
		                                   vk::ImageUsageFlagBits::eTransferDst,
		                               vk::ImageAspectFlagBits::eColor));
#ifdef DEBUG
		    String debugName;
		    debugName.format(
		        "%s%i",
		        specularTexturesNode.name.begin(),
		        graph.imageStore.size() - specularTexturesNode.idx[0]);
		    vk::DebugUtilsObjectNameInfoEXT objectNameInfo(
		        vk::ObjectType::eImage,
		        (uint64_t)VkImage(graph.imageStore.last().image),
		        debugName.begin());
		    renderer.ctx.dev.setDebugUtilsObjectNameEXT(objectNameInfo,
		                                                 renderer.ctx.dldi);
#endif
		    uint32_t firstIdx = specularTexturesNode.idx[0];
		    auto &   image    = graph.imageStore.last();
		    RenderGraph::uploadTexture(&renderer, host_tx, image);
			for (uint32_t objIdx : materialToObjectMapping[i]) {
				textureIndices[objIdx].specular =
				    graph.imageStore.size() - firstIdx - 1;
			}
	    }
    }

	if (graph.imageStore.size() == imageStoreSize) {
		for (int i = 0; i < renderer.MAX_FRAMES_IN_FLIGHT; ++i) {
			specularTexturesNode.idx[i] = imageStoreSize - 1;
		}
	}

  //   for (int i = 0; i < renderer.MAX_FRAMES_IN_FLIGHT; ++i) {
	//     for (int j = 0; j < specularTexturesNode.array_size; ++j) {
	// 		uint32_t imageIdx = std::min(uint32_t(graph.imageStore.size() - 1),
	// 		                             specularTexturesNode.idx[0] + j);
	// 		specularTexturesNode.views.push_back(
	// 		    graph.imageStore[imageIdx].view);
	// 	}
	// }

	txIndicesBufferNode.size = sizeof(TextureIdx) * (textureIndices.size());
	txIndicesBufferNode.create(&graph, &renderer);
	{
		BufferMapper mapper(txIndicesBufferNode.buffers[0]);
		std::memcpy(mapper.data,
		            textureIndices.begin(),
		            sizeof(TextureIdx) * textureIndices.size());
	}
}

void loadScene(Scene &             scene,
               RenderGraph::Graph &graph,
               Renderer &          renderer,
               const char *        assetNodeName,
               const String &      filename,
               bool                renormalize_origins)
{
	String str;
	str.format("%s/%s", scene.modulePath.begin(), assetNodeName);
	auto &assetNode = graph.getAssetNode(str.begin());
	if (!filename.empty())
		assetNode.objects =
		    geometryloader::load(filename.begin(), false, renormalize_origins);

	str.format("%s/position", scene.modulePath.begin());
	auto &posNode = graph.getVertexAttributeNode(str.begin());
	str.format("%s/normal", scene.modulePath.begin());
	auto &normalNode = graph.getVertexAttributeNode(str.begin());
	str.format("%s/tangent", scene.modulePath.begin());
	auto &tangentNode = graph.getVertexAttributeNode(str.begin());
	str.format("%s/uv", scene.modulePath.begin());
	auto &uvNode = graph.getVertexAttributeNode(str.begin());
	str.format("%s/transformations", scene.modulePath.begin());
	auto &transformationNode = graph.getBufferNode(str.begin());
	str.format("%s/objectIdxMap", scene.modulePath.begin());
	auto &objectIdxMapNode = graph.getBufferNode(str.begin());

	auto &meshData = assetNode.objects.meshData;
	auto  objCnt = meshData.perMesh.firstIndex.size();
	transformationNode.size = sizeof(glm::mat4) * objCnt;
	transformationNode.create(&graph, &renderer);

	if (transformationNode.buffers.size() > 0){
		BufferMapper mapper(transformationNode.buffers[0]);
		auto *data = (glm::mat4*)mapper.data;
		for (uint32_t i = 0; i < objCnt; ++i) {
			data[i] = meshData.perMesh.transformations[i];
			// data[i] = glm::mat4(1);
		}
	}

	// objIdxMapNode.size = sizeof(uint32_t) * objCnt;
	// objIdxMap.create(&renderer);

	scene.drawIdxMap.resize(objCnt);
	{
		// BufferMapper mapper(objIdxMap.buffers[0]);
		for (uint32_t i = 0; i < objCnt; ++i) {
			scene.drawIdxMap[i] = scene.objects.size();
			add_object(scene,
					   meshData.perMesh.names[i].c_str(),
					   SceneObjectType::MESH,
					   i,
					   meshData.perMesh.transformations[i]);
		}
	}
	
	auto &posBufferNode     = graph.bufferNodes[posNode.bufferIdx];
	auto &normalBufferNode  = graph.bufferNodes[normalNode.bufferIdx];
	auto &tangentBufferNode = graph.bufferNodes[tangentNode.bufferIdx];
	auto &uvBufferNode      = graph.bufferNodes[uvNode.bufferIdx];
	auto &indexBufferNode   = graph.bufferNodes[assetNode.indexBufferIdx];

	posBufferNode.size = sizeof(glm::vec3) *
	                     assetNode.objects.meshData.perVertex.positions.size();
	normalBufferNode.size =
	    sizeof(glm::vec3) * assetNode.objects.meshData.perVertex.normals.size();
	tangentBufferNode.size =
	    sizeof(glm::vec3) * assetNode.objects.meshData.perVertex.tangents.size();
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

	if (!normalBufferNode.buffers.empty()) {
		RenderGraph::AssetNode::uploadData(
			&renderer,
			assetNode.objects.meshData.perVertex.normals,
			normalBufferNode.buffers[0]);
	}
	
	if (!tangentBufferNode.buffers.empty()) {
		RenderGraph::AssetNode::uploadData(
			&renderer,
			assetNode.objects.meshData.perVertex.tangents,
			tangentBufferNode.buffers[0]);
	}
	
	if (!uvBufferNode.buffers.empty()) {
		RenderGraph::AssetNode::uploadData(&renderer,
										assetNode.objects.meshData.perVertex.uvs,
										uvBufferNode.buffers[0]);
	}

	RenderGraph::AssetNode::uploadData(
	    &renderer,
	    assetNode.objects.meshData.perTriangle.indices,
	    indexBufferNode.buffers[0]);

	if (graph.bufferNodeMap.contains("texture_indices")) {
		initTextures(graph,
					 renderer,
					 assetNode,
					 graph.getImageNode("albedo_textures"),
					 graph.getImageNode("specular_textures"),
					 graph.getBufferNode("texture_indices"));
	}
}

//@EXERCISE_FN 04
void updateCameraBuffer(App &               app,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const Camera &      cam,
                        uint32_t            idx)
{
	auto &scene = app.scenes.sub(app.active_scene);
	auto &camobj = scene.objects[cam.objIdx];
	auto &model  = scene.transformations[camobj.transformationIdx];

	glm::mat4 view = glm::inverse(model);
	glm::mat4 proj = glm::perspective(
	    glm::radians(cam.fov), cam.res.x / float(cam.res.y), cam.near, cam.far);

	proj[1][1] *= -1.f;

	auto str = String().format("%s/vp", scene.modulePath.begin());

	if (graph.bufferNodeMap.contains(str)) {
		auto &bufferNode = graph.getBufferNode(str.begin());
		auto device = renderer.ctx.dev;
		BufferMapper mapper(bufferNode.buffers[idx]);
		std::memcpy(mapper.data, &view, sizeof(glm::mat4));
		std::memcpy((uint8_t*)mapper.data + sizeof(glm::mat4), &proj, sizeof(glm::mat4));
	}
}

void downloadImage(const Renderer &renderer,
                   Image &         img,
                   void *          dst,
                   glm::ivec2      offset,
                   glm::ivec2      size)
{
	size_t size_per_pixel = 0;
	switch((VkFormat)img.format) {
		case VK_FORMAT_R8G8B8A8_SNORM:
			size_per_pixel = sizeof(char) * 4;
			break;
		case VK_FORMAT_R8G8B8A8_UNORM:
			size_per_pixel = sizeof(char) * 4;
			break;
		case VK_FORMAT_R8_UNORM:
			size_per_pixel = sizeof(char) * 1;
			break;
		case VK_FORMAT_R16G16B16A16_SFLOAT:
			size_per_pixel = sizeof(uint16_t) * 4;
			break;
		case VK_FORMAT_R32G32B32A32_SFLOAT:
			size_per_pixel = sizeof(float) * 4;
			break;
		case VK_FORMAT_R32G32B32_SFLOAT:
			size_per_pixel = sizeof(float) * 3;
			break;
		case VK_FORMAT_R32G32_SFLOAT:
			size_per_pixel = sizeof(float) * 2;
			break;
		case VK_FORMAT_R32_SFLOAT:
			size_per_pixel = sizeof(float) * 1;
			break;
		case VK_FORMAT_D32_SFLOAT:
			size_per_pixel = sizeof(float) * 1;
			break;
		case VK_FORMAT_R16G16_SFLOAT:
			size_per_pixel = sizeof(uint16_t) * 2;
			break;
		case VK_FORMAT_R16_SFLOAT:
			size_per_pixel = sizeof(uint16_t) * 1;
			break;
		case VK_FORMAT_R16_UINT:
			size_per_pixel = sizeof(uint16_t) * 1;
			break;
	default:
		fprintf(stderr, "not implemented\n");
		exit(EXIT_FAILURE);
	}

	Buffer stagingBuffer(VmaVulkanAllocation{renderer.ctx.vma_allocator},
	                     size.x * size.y * size_per_pixel,
	                     vk::BufferUsageFlagBits::eTransferDst,
	                     Buffer::host_visible_flags);

	{
		OneShotCommandBuffer cmd{renderer.ctx.dev,
		                         renderer.ctx.commandPool,
		                         renderer.ctx.graphicsQueue};
		auto                 prev_layout = img.layout;
		img.setLayout(cmd.cmd, vk::ImageLayout::eTransferSrcOptimal);

		vk::BufferImageCopy copyRegion;
		copyRegion.setBufferOffset(0)
			.setImageOffset({offset.x, offset.y, 0})
		    .setImageExtent({uint32_t(size.x), uint32_t(size.y), 1})
		    .imageSubresource.setAspectMask(vk::ImageAspectFlagBits::eColor)
		    .setLayerCount(1);

		cmd.cmd.copyImageToBuffer(
		    img.image, img.layout, stagingBuffer.ref.vkbuffer, {copyRegion});

		img.setLayout(cmd.cmd, prev_layout);
	}
	{
		BufferMapper mapper(stagingBuffer);
		std::memcpy(dst, mapper.data, stagingBuffer.info.size);
	}
}

void add_object(Scene &         scene,
                const String &  name,
                SceneObjectType type,
                uint32_t        dataIdx,
                glm::mat4       trans)
{
	if (type != SceneObjectType::OBJECT && dataIdx == ~0u) {
		fprintf(stderr, "ERROR: Leaf objects must have a valid dataIdx\n");
		assert(false);
		exit(EXIT_FAILURE);
	}

	if (type == SceneObjectType::OBJECT && dataIdx != ~0u) {
		fprintf(stderr, "ERROR: Abstract inner objects must NOT have a valid dataIdx\n");
		assert(false);
		exit(EXIT_FAILURE);
	}

	String final_name = name;
	for (uint32_t i = 0; scene.objectMap.contains(final_name); ++i) {
		final_name.format("%s%i", name.begin(), i);
	}

	SceObject obj;
	obj.parentIdx         = ~0u;
	obj.dataIdx           = dataIdx;
	obj.transformationIdx = scene.transformations.size();
	obj.nameIdx           = scene.names.size();
	obj.type              = type;
	scene.names.add(final_name);
	scene.transformations.add(trans);
	scene.objectMap.insert(final_name, scene.objects.size());
	scene.objects.add(obj);
}

void add_point_light(Scene &             scene,
                     RenderGraph::Graph &graph,
                     Renderer &          renderer,
                     PointLight          light)
{
	glm::mat4 trans{1};
	if (graph.bufferNodeMap.contains("lights")) {
		auto &lightBufferNode = graph.bufferNodes[graph.bufferNodeMap["lights"]];
		if (!lightBufferNode.buffers.empty()) {
			BufferMapper mapper(
			                    lightBufferNode.buffers[0]);
			PointLight * data = (PointLight *)mapper.data;
			trans             = glm::translate(glm::mat4(1), data->pos.xyz());
			data[scene.commonGPUState.numLights] = light;

			add_object(scene,
			           "Light",
			           SceneObjectType::POINTLIGHT,
			           scene.commonGPUState.numLights,
			           trans);
			++scene.commonGPUState.numLights;
		}
	}
}

void add_camera(App &app, Scene &scene, Camera cam, glm::mat4 model)
{
	cam.objIdx = scene.objects.size();

	add_object(
	    scene, "Camera", SceneObjectType::CAMERA, app.cameras.size(), model);
	app.cameras.add(cam);
}

void remove_object(Scene &scene, const String &name)
{
	uint32_t objIdx = scene.objectMap[name];
	{
		auto &obj = scene.objects[objIdx];

		if (obj.parentIdx < ~0u) return;

		if (obj.dataIdx == ~0) {
			scene.names.remove(objIdx);
			scene.transformations.remove(objIdx);
		}
		scene.objectMap.remove(name);
	}
	scene.objects.remove(objIdx);
}

//@EXERCISE_FN 03
glm::mat4 compute_local_to_world_space_trans(App &app, uint32_t objIdx)
{
	auto &    scene  = app.scenes.sub(app.active_scene);
	auto *    object = &scene.objects[objIdx];
	glm::mat4 localToWorld(1);

	//TODO go up the parent chain and compute the complete matrix
	//transforming from the objects local to the world coordinate
	//system

	//@EXERCISE delete this ==>
	for (; object->parentIdx != ~0u; object = &scene.objects[object->parentIdx]) {
		auto &parent = scene.objects[object->parentIdx];
		localToWorld =
		    scene.transformations[parent.transformationIdx] * localToWorld;
	}
	// until here <==
	return localToWorld;
}

//@EXERCISE_FN 03
void set_parent(App &app, uint32_t childIdx, uint32_t parentIdx)
{
	assert(childIdx != parentIdx);
	auto &scene  = app.scenes.sub(app.active_scene);
	auto &child  = scene.objects[childIdx];

	if (child.parentIdx < ~0u) {
		auto &parent       = scene.objects[child.parentIdx];
		auto  localToWorld =
		    compute_local_to_world_space_trans(app, child.parentIdx) *
		    scene.transformations[parent.transformationIdx];
		auto &childTrans = scene.transformations[child.transformationIdx];

		//TODO remove child from previous parent
		//@EXERCISE
		uint32_t idx = 0;
		while (idx < parent.children.size() && parent.children[idx] != childIdx)
			++idx;
		if (idx < parent.children.size()) parent.children.remove(idx);
		//until here <==

		// TODO removing the parent means the transformation is no longer
		// relative to the parent's coordinate system. If the old parent
		// had a transformation, this leads to an unexpected jump.
		// Compensate for this effect.
		//@EXERCISE
		scene.transformations[child.transformationIdx] =
		    localToWorld * childTrans;
		// until here <==
	}

	if (parentIdx < ~0u) {
		auto &parent       = scene.objects[parentIdx];
		auto localToWorld = compute_local_to_world_space_trans(app, parentIdx) *
		                    scene.transformations[parent.transformationIdx];
		auto &childTrans = scene.transformations[child.transformationIdx];

		// TODO setting the parent means again changing the relation
		// of our coordinate system. Compensate for any unexpected
		// effect similar to above.
		//@EXERCISE delete this ==>
		scene.transformations[child.transformationIdx] =
		    glm::inverse(localToWorld) * childTrans;
		//until here <==

		//TODO add this child to new list of children of the new parent
		//@EXERCISE delete this ==>
		parent.children.add(childIdx);
		//until here <==
	}

	//TODO set the parent
	//@EXERCISE delete this ==>
	child.parentIdx = parentIdx;
	// until here <==
}
