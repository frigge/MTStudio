# Parameters:
# $gbuffer          - location of the depth image.
# $geometry         - location of the scene_geometry module.
# $dependency       - RP dependencies.

[Buffer:settings]
    hostvisible = true;

[Image:img]
	format                       = r32;
	inherit_swapchain_resolution = true;

[DescriptorSet:output]
    textures = img:allgraphics;

[Include:comp] path = modules/compute.rg;
	shaderpath = shaders/ssao.comp.spv;
	dependency = $dependency;

	[DescriptorSet:comp/desc]
		storageimages = img:compute;
		textures      = $gbuffer/depth:compute;
		ubos          = settings:compute;

	[Pipeline:comp/pipe]
		descriptorsets = $geometry/common_state
		                $gbuffer/desc_read_only
		                comp/desc;