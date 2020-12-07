[Image:depth]
	format = r32;

[Image:normal]
	format = rgba16;

[Image:uv]
	format = rg16;

[DescriptorSet:output_rt_normal]
	textures = normal:allgraphics;

[DescriptorSet:output_rt_depth]
	textures = depth:allgraphics;

[DescriptorSet:output_uv]
	textures = uv:allgraphics;