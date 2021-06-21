[Image:position]
	format = rgba32;
	inherit_swapchain_resolution = true;

[Image:normal]
	format = rgba32;
	inherit_swapchain_resolution = true;

[Image:tangent]
	format = rgba32;
	inherit_swapchain_resolution = true;

[Image:uv]
	format = rg32;
	inherit_swapchain_resolution = true;

[Image:objectidx]
	format = r16u;
	inherit_swapchain_resolution = true;

[Image:depth]
	inherit_swapchain_resolution = true;
	format = r32;

[DescriptorSet:desc]
	storageimages = position:all
	                normal:all
	                tangent:all
	                uv:all
	                objectidx:all
	                depth:all;


[DescriptorSet:output_rt_position]
	textures = position:allgraphics;

[DescriptorSet:output_rt_normal]
	textures = normal:allgraphics;

[DescriptorSet:output_rt_tangent]
	textures = tangent:allgraphics;

[DescriptorSet:output_rt_uv]
	textures = uv:allgraphics;

[DescriptorSet:output_rt_objectidx]
	textures = objectidx:allgraphics;

[DescriptorSet:output_rt_depth]
	textures = depth:allgraphics;
