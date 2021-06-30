[Shader:vert] path = shaders/gbuffer.vert.spv;
[Shader:frag] path = shaders/gbuffer.frag.spv;

[Image:normal]    format = rgba16;
[Image:tangent]   format = rgba16;
[Image:position]  format = rgba16;
[Image:uv]        format = rg32;
[Image:objectidx]
	transfer_source = true;
	format          = r16u;

[Image:depth] format = d32;

[DescriptorSet:desc]

# TODO use the hits rendergraph module

[DescriptorSet:gbuffer]
	textures = position:all
	           normal:all
			   tangent:all
			   uv:all;

	storageimages = objectidx:all;

[Pipeline:pipeline]
	assets         = $asset;
	descriptorsets = desc;
	shaders        = vert:vertex:main
	                 frag:fragment:main;

[RenderPass:gbuffer]
	pipelines  = pipeline;
	depthimage = depth;
	clearcolor = 0 0 0 0;
	cleardepth = 1;
	outputs    = position normal tangent uv objectidx;

#debugging outputs
[DescriptorSet:output_normal]   textures = normal:allgraphics;
[DescriptorSet:output_tangent]  textures = tangent:allgraphics;
[DescriptorSet:output_position] textures = position:allgraphics;
[DescriptorSet:output_uv]       textures = uv:allgraphics;
[DescriptorSet:output_depth]    textures = depth:allgraphics;