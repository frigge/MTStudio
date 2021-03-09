[Image:origin]
	format = rgba32;
	inherit_swapchain_resolution = true;

[Image:direction]
	format = rgba32;
	inherit_swapchain_resolution = true;

[Image:tmax]
	inherit_swapchain_resolution = true;
	format = r32;

[DescriptorSet:output_sd_origin]
	textures = origin:allgraphics;

[DescriptorSet:output_sd_direction]
	textures = direction:allgraphics;

[DescriptorSet:output_sd_tmas]
	textures = tmax:allgraphics;
