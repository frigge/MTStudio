#include "glm_include.h"
#include "scene_config.h"

void downloadImage(const Renderer &renderer,
                   Image &         img,
                   void *          dst,
                   glm::ivec2      offset,
                   glm::ivec2      size,
                   int             level,
                   int             layer)
{
	renderer.waitIdle();
	size_t size_per_pixel = 0;
	switch((VkFormat)img.format) {
		case VK_FORMAT_R8G8B8A8_SNORM:
			size_per_pixel = sizeof(uint8_t) * 4;
			break;
		case VK_FORMAT_R8G8B8A8_UNORM:
			size_per_pixel = sizeof(uint8_t) * 4;
			break;
		case VK_FORMAT_R8_UINT:
			size_per_pixel = sizeof(uint8_t) * 1;
			break;
		case VK_FORMAT_R8_UNORM:
			size_per_pixel = sizeof(uint8_t) * 1;
			break;
		case VK_FORMAT_R8G8_SNORM:
			size_per_pixel = sizeof(int8_t) * 2;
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
		case VK_FORMAT_R32_UINT:
			size_per_pixel = sizeof(uint32_t) * 1;
			break;
	default:
		fprintf(stderr, "not implemented\n");
		assert(false);
		exit(EXIT_FAILURE);
	}

	Buffer stagingBuffer(VmaBufferAllocation{renderer.ctx.vma_allocator},
	                     size.x * size.y * size_per_pixel,
	                     vk::BufferUsageFlagBits::eTransferDst,
	                     Buffer::host_visible_flags);

	{
		OneShotCommandBuffer cmd{renderer.ctx.dev,
		                         renderer.ctx.commandPool,
		                         renderer.ctx.queue.queue};
		auto                 prev_layout = img.layout;
		img.setLayout(cmd.cmd, vk::ImageLayout::eTransferSrcOptimal);

		vk::BufferImageCopy copyRegion;
		copyRegion.setBufferOffset(0)
			.setImageOffset({offset.x, offset.y, 0})
		    .setImageExtent({uint32_t(size.x), uint32_t(size.y), 1})
		    .imageSubresource.setAspectMask(vk::ImageAspectFlagBits::eColor)
			.setBaseArrayLayer(layer)
		    .setLayerCount(1)
			.setMipLevel(level);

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
	for (uint32_t i = 1; scene.objects.contains(final_name); ++i) {
		final_name.format("%s%i", name.begin(), i);
	}

	SceObject obj;
	obj.parentIdx = ~0u;
	obj.dataIdx   = dataIdx;
	obj.idx       = scene.objects.size();
	obj.type      = type;
	scene.transformations.add(trans);
	scene.objects.insert(final_name, obj);
}

void add_mesh(App                &app,
              Scene              &scene,
              MeshDesc            mesh,
              const String        name,
              glm::mat4           trans)
{
	add_object(scene, name, SceneObjectType::MESH, app.meshes.size(), trans);
	app.meshes.add(mesh);
}

void add_point_light(App &               app,
                     Scene &             scene,
                     RenderGraph::Graph &graph,
                     Renderer &          renderer,
                     PointLight          light,
                     const String &      name)
{
	if (graph.bufferNodeMap.contains("lights")) {
		auto &lightBufferNode = graph.bufferNodes[graph.bufferNodeMap["lights"]];
		if (!lightBufferNode.buffers.empty()) {
			BufferMapper mapper(lightBufferNode.buffers[0]);
			PointLight * data = (PointLight *)mapper.data;
			data[app.commonGPUState.numLights] = light;

			add_object(scene,
			           name == "" ? "PointLight" : name,
			           SceneObjectType::POINTLIGHT,
			           app.commonGPUState.numLights,
			           glm::translate(glm::mat4(1), light.pos.xyz()));
			++app.commonGPUState.numLights;
		}
	}
}

void add_area_light(App &               app,
                    Scene &             scene,
                    RenderGraph::Graph &graph,
                    Renderer &          renderer,
                    AreaLight           light,
                    const String &      name)
{
	if (graph.bufferNodeMap.contains("area_lights")) {
		auto &lightBufferNode = graph.bufferNodes[graph.bufferNodeMap["area_lights"]];
		if (!lightBufferNode.buffers.empty()) {
			BufferMapper mapper(lightBufferNode.buffers[0]);
			AreaLight * data = (AreaLight *)mapper.data;
			data[app.commonGPUState.numAreaLights] = light;

			add_object(scene,
			           name == "" ? "AreaLight" : name,
			           SceneObjectType::RECTLIGHT,
			           app.commonGPUState.numAreaLights,
			           light.trans);

			++app.commonGPUState.numAreaLights;
		}
	}
}

void add_camera(
    App &app, Scene &scene, Camera cam, glm::mat4 model, const String &name)
{
	cam.objIdx = scene.objects.size();

	add_object(scene,
	           name == "" ? "Camera" : name,
	           SceneObjectType::CAMERA,
	           app.cameras.size(),
	           model);
	app.cameras.add(cam);
}

void remove_light(App &app, RenderGraph::Graph &graph, Scene &scene, uint32_t lightIdx) {
    if (graph.bufferNodeMap.contains("lights")) {
        auto &lightBufferNode = graph.bufferNodes[graph.bufferNodeMap["lights"]];
        if (!lightBufferNode.buffers.empty()) {

            // Update lights of higher indices.
            for(auto &obj : scene.objects.list) {
                if(obj.type == SceneObjectType::POINTLIGHT) {
                    if (obj.dataIdx > lightIdx) --obj.dataIdx;
                    else if(obj.dataIdx == lightIdx) obj.dataIdx = ~0;
                }
            }
            BufferMapper mapper(
                    lightBufferNode.buffers[0]);
            PointLight * data = (PointLight *)mapper.data;
            for(uint32_t i = lightIdx+1; i < app.commonGPUState.numLights; ++i) {
                data[i-1] = data[i];
            }
        }
        --app.commonGPUState.numLights;
    }
}

void remove_object(Scene &scene, const String &name)
{
	uint32_t objIdx = scene.objects.map[name];
	auto    &obj    = scene.objects.sub(objIdx);

	if (obj.parentIdx < ~0u) {
		auto &parent = scene.objects.sub(obj.parentIdx);
		uint32_t parent_this_idx = ~0u;
		for (uint32_t i = 0; i < parent.children.size(); ++i) {
			if (parent.children[i] == objIdx) {
				parent_this_idx = i;
			}
		}
		assert(parent_this_idx < ~0u);
		parent.children.remove(parent_this_idx);
	}

	scene.transformations.remove(objIdx);
	scene.objects.remove(name);
}

glm::mat4 compute_local_to_world_space_trans(App &app, uint32_t objIdx)
{
	auto &    scene  = app.scenes.sub(app.active_scene);
	auto *    object = &scene.objects.sub(objIdx);
	glm::mat4 localToWorld(1);

	for (; object->parentIdx != ~0u;
	     object = &scene.objects.sub(object->parentIdx)) {
		auto &parent = scene.objects.sub(object->parentIdx);
		localToWorld =
		    scene.transformations[parent.idx] * localToWorld;
	}
	return localToWorld;
}

void set_parent(App &app, uint32_t childIdx, uint32_t parentIdx)
{
	assert(childIdx != parentIdx);
	auto &scene  = app.scenes.sub(app.active_scene);
	auto &child  = scene.objects.sub(childIdx);

	if (child.parentIdx < ~0u) {
		auto &parent       = scene.objects.sub(child.parentIdx);
		auto  localToWorld =
		    compute_local_to_world_space_trans(app, child.parentIdx) *
		    scene.transformations[parent.idx];
		auto &childTrans = scene.transformations[child.idx];

		uint32_t idx = 0;
		while (idx < parent.children.size() && parent.children[idx] != childIdx)
			++idx;
		if (idx < parent.children.size()) parent.children.remove(idx);

		scene.transformations[child.idx] =
		    localToWorld * childTrans;
	}

	if (parentIdx < ~0u) {
		auto &parent       = scene.objects.sub(parentIdx);
		auto localToWorld = compute_local_to_world_space_trans(app, parentIdx) *
		                    scene.transformations[parent.idx];
		auto &childTrans = scene.transformations[child.idx];

		scene.transformations[child.idx] =
		    glm::inverse(localToWorld) * childTrans;
		parent.children.add(childIdx);
	}

	child.parentIdx = parentIdx;
}
