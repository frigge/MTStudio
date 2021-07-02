# Parameters:
# rays
# hits
# gbuffer
# geometry
# dependency

[Buffer:settings]
    hostvisible = true;

[Image:img]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[Include:comp] path = modules/compute.rg;
	shaderpath  = shaders/ssr.comp.spv;
	dependency = $dependency;

[DescriptorSet:compu/desc]
	storageimages = $hits:compute;

	[Pipeline:comp/pipe]
		descriptorsets = $geometry/common_state
		                 $gbuffer/gbuffer
						 $rays
		                 comp/desc;