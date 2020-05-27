[Shader:vert] path = shaders/gbuffer.vert.spv;
[Shader:frag] path = shaders/gbuffer.frag.spv;

[Image:normal]    format = rgba16;
[Image:position]  format = rgba16;
[Image:uv]        format = rgba16;
[Image:objectidx]
	transfer_source = true;
	format          = r16u;

[DescriptorSet:desc]

[Pipeline:pipeline]
	descriptorsets = desc;
	shaders        = vert:vertex:main
	                 frag:fragment:main;

[RenderPass:gbuffer]
	pipelines  = pipeline;
	depth      = true;
	clearcolor = 0 0 0 0;
	cleardepth = 1;
	outputs    = position normal uv objectidx;

#debugging outputs
[DescriptorSet:output_normal]   textures = normal:allgraphics;
[DescriptorSet:output_position] textures = position:allgraphics;
[DescriptorSet:output_uv]       textures = uv:allgraphics;