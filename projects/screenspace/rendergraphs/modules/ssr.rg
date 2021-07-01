# Parameters:
# color      - color image to take reflection from.
# gbuffer    - location of the depth image.
# geometry   - location of the scene_geometry module.
# dependency - RP dependencies.

[Buffer:settings]
    hostvisible = true;

[Image:img]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[DescriptorSet:output]
    textures = img:allgraphics;

[Include:comp] path = modules/compute.rg;
	shaderpath  = shaders/ssr.comp.spv;
	dependency = $dependency;

	[DescriptorSet:comp/desc]
		ubos          = settings:compute;
		textures      = $gbuffer/depth:compute
		                $color:compute;
		storageimages = img:compute;

	[Pipeline:comp/pipe]
		descriptorsets = $geometry/common_state
		                 $gbuffer/gbuffer
		                 comp/desc;