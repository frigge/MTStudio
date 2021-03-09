[Image:origin]
	format = rgba32;
	inherit_swapchain_resolution = true;

[Image:direction]
	format = rgba32;
	inherit_swapchain_resolution = true;

[DescriptorSet:output_rt_origin]
	textures = origin:allgraphics;

[DescriptorSet:output_rt_direction]
	textures = direction:allgraphics;
