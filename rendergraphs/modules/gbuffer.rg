[Shader:vert] path = shaders/gbuffer.vert.spv;
[Shader:frag] path = shaders/gbuffer.frag.spv;

[Shader:vert_jittered] path = shaders/gbuffer_jittered.vert.spv;

[Image:normal]    format = rgba16;
[Image:tangent]   format = rgba16;
[Image:position]  format = rgba16;
[Image:uv]        format = rgba16;
[Image:objectidx]
	transfer_source = true;
	format          = r16u;

[Image:depth] format = d32;

[DescriptorSet:desc]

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

[Pipeline:pipeline_jittered]
	assets         = $asset;
	descriptorsets = desc;
	enabled        = false;
	shaders        = vert_jittered:vertex:main
	                 frag:fragment:main;

[RenderPass:gbuffer]
	pipelines  = pipeline;
	             #pipeline_jittered;
	depthimage = depth;
	depth      = true;
	clearcolor = 0 0 0 0;
	cleardepth = 1;
	outputs    = position normal tangent uv objectidx;

#debugging outputs
[DescriptorSet:output_normal]   textures = normal:allgraphics;
[DescriptorSet:output_tangent]  textures = tangent:allgraphics;
[DescriptorSet:output_position] textures = position:allgraphics;
[DescriptorSet:output_uv]       textures = uv:allgraphics;