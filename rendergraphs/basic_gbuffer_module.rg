[VertexAttribute:position]
	format = rgb32;

[VertexAttribute:normal]
	format = rgb32;

[VertexAttribute:uv]
	format = rg32;

[Asset:scene]
	attributes = position normal uv;

[Shader:gbuffer]
	vertex   = shaders/gbuffer.vert.spv;
	fragment = shaders/gbuffer.frag.spv;

[Image:gbuffer_normal]
	format = rgba16;

[Image:gbuffer_albedo]
	format = rgba16;

[Image:gbuffer_specular]
	format = rgba16;

[DescriptorSet:gbuffer]

[Pipeline:gbuffer]
	assets         = scene;
	descriptorset  = gbuffer;
	shader         = gbuffer;

[RenderPass:gbuffer]
	pipelines      = gbuffer;
	depth          = true;
	clearcolor     = 1 1 1 1;
	cleardepth     = 1;
	outputs        = gbuffer_normal gbuffer_albedo gbuffer_specular;