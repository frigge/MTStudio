[Shader:vert] path = shaders/multi_viewport_gbuffer.vert.spv;
[Shader:frag] path = shaders/multi_viewport_gbuffer.frag.spv;
[Shader:geom] path = shaders/multi_viewport_gbuffer.geom.spv;

[Image:normal]    format = rgba16;
[Image:tangent]   format = rgba16;
[Image:position]  format = rgba16;
[Image:uv]        format = rgba16;
[Image:objectidx]
	transfer_source = true;
	format          = r16u;

[DescriptorSet:desc]

[Pipeline:pipeline]
	assets         = $asset;
	descriptorsets = desc;
	shaders        = vert:vertex:main
	                 frag:fragment:main
	                 geom:geometry:main;
	pushconstants  = 4:allgraphics;

[RenderPass:gbuffer]
	pipelines  = pipeline;
	depth      = true;
	clearcolor = 0 0 0 0;
	cleardepth = 1;
	outputs    = position normal tangent uv objectidx;

#debugging outputs
[DescriptorSet:output_normal]   textures = normal:allgraphics;
[DescriptorSet:output_tangent]  textures = tangent:allgraphics;
[DescriptorSet:output_position] textures = position:allgraphics;
[DescriptorSet:output_uv]       textures = uv:allgraphics;