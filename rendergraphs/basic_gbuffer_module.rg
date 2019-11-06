[VertexAttribute:position]
	format = rgb32;

[VertexAttribute:normal]
	format = rgb32;

[VertexAttribute:uv]
	format = rg32;

[Asset:scene]
	attributes = position normal uv;

[Shader:gbuffer_vertex]
	path = shaders/gbuffer.vert.spv;

[Shader:gbuffer_fragment]
	path = shaders/gbuffer.frag.spv;

[Image:gbuffer_normal]
	format = rgba16;

[Image:gbuffer_position]
	format = rgba16;

[DescriptorSet:gbuffer]

[Pipeline:gbuffer]
	assets         = scene;
	descriptorsets = gbuffer;
	shaders        = gbuffer_vertex:vertex:main gbuffer_fragment:fragment:main;

[RenderPass:gbuffer]
	pipelines      = gbuffer;
	depth          = true;
	clearcolor     = 1 1 1 1;
	cleardepth     = 1;
	outputs        = gbuffer_position gbuffer_normal;