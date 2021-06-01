[Image:normal]
	format = rgba16;

[Image:position]
	format = rgba16;

[Image:uv]
	format = rgba16;

[Image:objectidx]
	format = r16u;

[Image:depth]
	format = d32;

[RenderPass:gbuffer]
	depthimage = depth;
	clearcolor = 0 0 0 0;
	cleardepth = 1;
	outputs    = position normal uv objectidx;

#debugging outputs
[DescriptorSet:output_normal]
	textures = normal:allgraphics;

[DescriptorSet:output_position]
	textures = position:allgraphics;

[DescriptorSet:output_uv]
	textures = uv:allgraphics;