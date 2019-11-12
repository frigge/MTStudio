[VertexAttribute:position]
	format = rgb32;

[VertexAttribute:normal]
	format = rgb32;

[VertexAttribute:uv]
	format = rg32;

[Asset:scene]
	attributes = position normal uv;

[Image:gbuffer_normal]
	format = rgba16;

[Image:gbuffer_position]
	format = rgba16;

[DescriptorSet:gbuffer]
	storageimages = gbuffer_normal gbuffer_position

[Shader:gbuffer_vertex]
	path = shaders/gbuffer.rgen.spv;

[Shader:gbuffer_fragment]
	path = shaders/gbuffer.chit.spv;

[Pipeline:gbuffer]
	assets         = scene;
	descriptorsets = gbuffer;
	shaders        = gbuffer_raygen:raygen:main gbuffer_hit:closesthit:main;

[RenderPass:gbuffer]
	pipelines      = gbuffer;
	depth          = true;
	clearcolor     = 1 1 1 1;
	cleardepth     = 1;
	outputs        = gbuffer_position gbuffer_normal;