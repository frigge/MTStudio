#include "glm_include.h"
#include "scene_config.h"
#include "gui.h"

glm::mat4 compute_local_to_world_space_trans(App &app, uint32_t objIdx)
{
	auto &    scene  = app.scenes[app.active_scene];
	auto &    object = scene.objects[objIdx];
	glm::mat4 localToWorld(1);

	//TODO go up the parent chain and compute the complete matrix
	//transforming from the objects local to the world coordinate
	//system

	//@EXERCISE delete this ==>
	for (; object.parentIdx != ~0u; object = scene.objects[object.parentIdx]) {
		auto &parent = scene.objects[object.parentIdx];
		localToWorld =
		    scene.transformations[parent.transformationIdx] * localToWorld;
	}
	// until here <==
	return localToWorld;
}

void apply_transforms_to_leafs(App &      app,
                               uint32_t   objIdx,
                               glm::mat4 *gpuTransformations,
                               glm::mat4  trans = glm::mat4(1))
{
	Scene &scene = app.scenes[app.active_scene];
	auto &object = scene.objects[objIdx];
	auto &objectTrans = scene.transformations[object.transformationIdx];

	//TODO update passed through transformation to gather all
	//transformations of the chain
	trans = trans * objectTrans;

	//TODO if this is a leaf node, update the object.meshIdx'th gpu
	//transformation.
	/*
	???
	*/
	//@EXERCISE delete this ==>
	if (object.meshIdx != ~0u) { gpuTransformations[object.meshIdx] = trans; }
	// until here <==

	//TODO recursively pass updated transformation to all children
	/*
	???
	*/

	//@EXERCISE delete this ==>
	for (uint32_t childIdx : object.children) {
		apply_transforms_to_leafs(app, childIdx, gpuTransformations, trans);
	}
	// until here <==
}

void set_parent(App &app, uint32_t childIdx, uint32_t parentIdx)
{
	auto &scene  = app.scenes[app.active_scene];
	auto &child  = scene.objects[childIdx];

	if (child.parentIdx < ~0u) {
		auto &parent = scene.objects[child.parentIdx];
		//TODO remove child from previous parent
		/*
		???
		*/
		//@EXERCISE delete this ==>
		uint32_t idx = 0;
		while (idx < parent.children.size() && parent.children[idx] != childIdx)
			++idx;
		if (idx < parent.children.size()) parent.children.remove(idx);
		//until here <==
	}
	if (parentIdx < ~0u) {
		auto &parent      = scene.objects[parentIdx];
		auto &parentTrans = scene.transformations[parent.transformationIdx];
		auto &childTrans  = scene.transformations[child.transformationIdx];

		//TODO setting the parent means the transformation is now
		//relative to the parent's coordinate system. If the new parent
		//already has a transformation, this leads to a unexpected
		//jump. Compensate for this effect.
		/*
		???
		*/
		//@EXERCISE delete this ==>
		scene.transformations[child.transformationIdx] =
		    glm::inverse(parentTrans) * childTrans;
		//until here <==

		//TODO add this child to new list of children of the new parent
		/*
		???
		*/
		//@EXERCISE delete this ==>
		parent.children.add(childIdx);
		//until here <==
	} else if (child.parentIdx < ~0u) {
		auto &parent      = scene.objects[child.parentIdx];
		auto &parentTrans = scene.transformations[parent.transformationIdx];
		auto &childTrans  = scene.transformations[child.transformationIdx];

		//TODO removing the parent means again changing the realtion
		//of our coordinate system. Compensate for any unexpected
		//effect similar to above.
		/*
		???
		*/
		//@EXERCISE delete this ==>
		scene.transformations[child.transformationIdx] = parentTrans * childTrans;
		// until here <==
	}

	//TODO set the parent
	/*
	???
	*/
	//@EXERCISE delete this ==>
	child.parentIdx = parentIdx;
	// until here <==
}

uint32_t findSuitableQueueFamily(vk::PhysicalDevice physicalDevice)
{
	//TODO get all QueueFamilyProperties from the physicalDevice and
	//find a suitable queueFamily for all our purposes (graphics,
	//compute and transfer) and return the index of the first fitting
	//one.

	//@EXERCISE delete this ==>
	std::vector<vk::QueueFamilyProperties> queueFamilies =
	    physicalDevice.getQueueFamilyProperties();
	printf("found %lu QueueFamilies\n", queueFamilies.size());
	for (uint32_t i = 0; i < queueFamilies.size(); ++i) {
		auto fam = queueFamilies[i];
		if (fam.queueFlags &
		    (vk::QueueFlagBits::eGraphics | vk::QueueFlagBits::eCompute |
		     vk::QueueFlagBits::eTransfer)) {
			return i;
		}
	}
	// until here <==
	throw std::runtime_error("could not find suitable queue family");
}

vk::PhysicalDevice findPhysicalDevice(
    vk::Instance instance, vk::PhysicalDeviceFeatures wantedDeviceFeatures)
{
	// TODO get a list of all physical devices from the instance and
	// return one that supports all wanted features. Feel free to
	// consider any other requirements you might come up with.

	//@EXERCISE delete this ==>
	std::vector<vk::PhysicalDevice> devices =
	    instance.enumeratePhysicalDevices();

	if (devices.empty()) {
		throw std::runtime_error("No GPU with Vulkan support available\n");
	}

	printf("found %lu device(s)\n", devices.size());

	vk::PhysicalDevice physicalDevice = devices[0];
	vk::PhysicalDeviceProperties deviceProperties;
	// only try to find another device if default one is not suitable
	if (!isDeviceSuitable(
	        physicalDevice, wantedDeviceFeatures, &deviceProperties)) {
		physicalDevice = nullptr;
		for (auto &device : devices) {
			if (isDeviceSuitable(
			        device, wantedDeviceFeatures, &deviceProperties)) {
				physicalDevice = device;
				break;
			}
		}
	}

	if (!physicalDevice) {
		printf("ERROR: could not find a suitable physical device\n");
		exit(EXIT_FAILURE);
	}

	printf("Found device: %s\n", deviceProperties.deviceName);
	// until here <==

	return physicalDevice;
}

void Device::setupDevice()
{
	vk::PhysicalDeviceFeatures wantedDeviceFeatures = {};

	//TODO enable the multiDrawIndirect (remember
	//vkCmdDrawIndexedIndirect? doesn't work if the feature is not
	//enabled). The validation layers (DEBUG mode !!) might tell you
	//about other features you need to enable here as well.

	//@EXERCISE
	//delete this ==>
	wantedDeviceFeatures.multiDrawIndirect              = VK_TRUE;
	wantedDeviceFeatures.vertexPipelineStoresAndAtomics = VK_TRUE;
	wantedDeviceFeatures.shaderFloat64                  = VK_TRUE;
	wantedDeviceFeatures.fragmentStoresAndAtomics       = VK_TRUE;
	wantedDeviceFeatures.fillModeNonSolid               = VK_TRUE;
	// until here <==

	physicalDevice = findPhysicalDevice(instance, wantedDeviceFeatures);
	queueFamily    = findSuitableQueueFamily(physicalDevice);

	vk::DeviceQueueCreateInfo queueCreateInfo = {};
	float                     queuePriority   = 1.0f;

	//TODO fill the queueCreateInfo with our found queueFamily
	//@EXERCISE delete this ==>
	queueCreateInfo.setQueueFamilyIndex(queueFamily)
	    .setQueueCount(1)
	    .setPQueuePriorities(&queuePriority);
	// until here <==

	findSupportedDeviceExtensions(supportedDeviceExtensions, physicalDevice);
	Array<const char *> enabledDeviceExtensions;
	//TODO enable the device extension for swapchains (look at the api
	//specification to find the correct name) using the familiar
	//enableExtension function
	//@EXERCISE delete this ==>
	enableDeviceExtension(
	    supportedDeviceExtensions, enabledDeviceExtensions, "VK_KHR_swapchain");
	// enableDeviceExtension(enabledDeviceExtensions, "VK_NV_ray_tracing");;
	// enableDeviceExtension(enabledDeviceExtensions,
	// "VK_KHR_shader_draw_parameters");
	// enableDeviceExtension(enabledDeviceExtensions,
	// "VK_KHR_get_memory_requirements2"); until here <==
	vk::DeviceCreateInfo createInfo = {};

	//TODO fill the createInfo struct with all necessary information
	//@EXERCISE delete this ==>
	createInfo.setPQueueCreateInfos(&queueCreateInfo);
	createInfo.setQueueCreateInfoCount(1);

	createInfo.setPEnabledFeatures(&wantedDeviceFeatures);

	createInfo.enabledExtensionCount   = uint32_t(enabledDeviceExtensions.size());
	createInfo.ppEnabledExtensionNames = enabledDeviceExtensions.begin();

	createInfo.enabledLayerCount   = static_cast<uint32_t>(layers.size());
	createInfo.ppEnabledLayerNames = layers.begin();
	// until here <==

	dev = physicalDevice.createDevice(createInfo);

	//we will use one queue for everything
	graphicsQueue = dev.getQueue(defaultDeviceIdx, 0);
	presentQueue  = graphicsQueue;
}
