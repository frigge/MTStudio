[Image:depth]
	inherit_swapchain_resolution = true;
	format = r32;

[Image:normal]
	format = rgba16;
	inherit_swapchain_resolution = true;

[Image:tangent]
	format = rgba16;
	inherit_swapchain_resolution = true;

[Image:uv]
	format = rg16;
	inherit_swapchain_resolution = true;


[DescriptorSet:rt_hits]
	storageimages = depth:all
	                normal:all
	                tangent:all
	                uv:all;


[DescriptorSet:output_rt_normal]
	textures = normal:allgraphics;

[DescriptorSet:output_rt_tangent]
	textures = tangent:allgraphics;

[DescriptorSet:output_rt_depth]
	textures = depth:allgraphics;

[DescriptorSet:output_uv]
	textures = uv:allgraphics;
