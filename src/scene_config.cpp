#include "glm_include.h"
#include "scene_config.h"

//@EXERCISE_FN 04
void updateCameraBuffer(App &               app,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const Camera &      cam,
                        uint32_t            idx)
{
	if (app.scenes.list.empty()) return;
	auto &scene  = app.scenes.sub(app.active_scene);
	auto str = String().format("%s/vp", scene.modulePath.begin());

	if (graph.bufferNodeMap.contains(str)) {
		auto &camobj = scene.objects[cam.objIdx];
		auto &model  = scene.transformations[camobj.transformationIdx];

		glm::mat4 view = glm::inverse(model);
		glm::mat4 proj = glm::perspective(glm::radians(cam.fov),
		                                  cam.res.x / float(cam.res.y),
		                                  cam.near,
		                                  cam.far);

		proj[1][1] *= -1.f;

		auto &       bufferNode = graph.getBufferNode(str.begin());
		auto         device     = renderer.ctx.dev;
		BufferMapper mapper(bufferNode.buffers[idx]);
		std::memcpy(mapper.data, &view, sizeof(glm::mat4));
		std::memcpy((uint8_t *)mapper.data + sizeof(glm::mat4),
		            &proj,
		            sizeof(glm::mat4));
	}
}

void downloadImage(const Renderer &renderer,
                   Image &         img,
                   void *          dst,
                   glm::ivec2      offset,
                   glm::ivec2      size)
{
	renderer.ctx.dev.waitIdle();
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
	for (uint32_t i = 1; scene.objectMap.contains(final_name); ++i) {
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

void add_point_light(App &               app,
                     Scene &             scene,
                     RenderGraph::Graph &graph,
                     Renderer &          renderer,
                     PointLight          light)
{
	if (graph.bufferNodeMap.contains("lights")) {
		auto &lightBufferNode = graph.bufferNodes[graph.bufferNodeMap["lights"]];
		if (!lightBufferNode.buffers.empty()) {
			BufferMapper mapper(lightBufferNode.buffers[0]);
			PointLight * data = (PointLight *)mapper.data;
			data[app.commonGPUState.numLights] = light;

			if (!graph.bufferNodeMap.contains("area_lights")) {
				add_object(scene,
				           "Light",
				           SceneObjectType::POINTLIGHT,
				           app.commonGPUState.numLights,
				           glm::translate(glm::mat4(1), light.pos.xyz()));
			}
			++app.commonGPUState.numLights;
		}
	}
	add_area_light(app, scene, graph, renderer,
	               AreaLight{light.pos, glm::vec4(0), glm::vec4(0), light.color,
	                         uint32_t(SceneObjectType::POINTLIGHT)});
}

void add_area_light(App &               app,
                    Scene &             scene,
                    RenderGraph::Graph &graph,
                    Renderer &          renderer,
                    AreaLight           light)
{
	if (graph.bufferNodeMap.contains("area_lights")) {
		auto &lightBufferNode = graph.bufferNodes[graph.bufferNodeMap["area_lights"]];
		if (!lightBufferNode.buffers.empty()) {
			BufferMapper mapper(lightBufferNode.buffers[0]);
			AreaLight * data = (AreaLight *)mapper.data;
			data[app.commonGPUState.numAreaLights] = light;
			
			add_object(scene,
			           "AreaLight",
			           SceneObjectType(light.type),
			           app.commonGPUState.numAreaLights,
			           glm::translate(glm::mat4(1), light.pos.xyz()));
			
			++app.commonGPUState.numAreaLights;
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
