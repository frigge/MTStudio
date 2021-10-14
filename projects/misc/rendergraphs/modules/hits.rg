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

[Image:depth]
	format = d32;
	inherit_swapchain_resolution = true;

[Image:objectidx]
	format = r16u;
	inherit_swapchain_resolution = true;


[DescriptorSet:desc]
	storageimages = position:all
	                normal:all
	                tangent:all
	                uv:all
	                depth:all
	                objectidx:all;

[DescriptorSet:desc_read_only]
	textures = position:all
	           normal:all
	           tangent:all
	           uv:all
	           depth:all;
	storageimages = objectidx:all;


[DescriptorSet:output_position]
	textures = position:allgraphics;

[DescriptorSet:output_normal]
	textures = normal:allgraphics;

[DescriptorSet:output_tangent]
	textures = tangent:allgraphics;

[DescriptorSet:output_uv]
	textures = uv:allgraphics;

[DescriptorSet:output_depth]
	textures = depth:allgraphics;
