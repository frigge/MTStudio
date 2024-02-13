[Image:origin]
	format = rgba32;
	inherit_swapchain_resolution = true;
    arraysize = $num_rays;

[Image:direction]
	format = rgba32;
	inherit_swapchain_resolution = true;
    arraysize = $num_rays;

[DescriptorSet:desc]
	storageimages = origin:all
	                direction:all;

[DescriptorSet:desc_read_only]
	textures = origin:all
	           direction:all;

[DescriptorSet:output_rt_origin]
	textures = origin:allgraphics;

[DescriptorSet:output_rt_direction]
	textures = direction:allgraphics;
