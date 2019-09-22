[UniformBuffer:mvp]
	size = 192;

[VertexAttribute:position]
	format = rgb32;

[VertexAttribute:normal]
	format = rgb32;

[VertexAttribute:uv]
	format = rgb32;

[Asset:scene]
	attributes = position normal uv;

[Shader:forward]
	vertex   = shaders/diffuse_forward.vert.spv;
	fragment = shaders/diffuse_forward.frag.spv;

[DescriptorSet:forward]
	ubos = mvp;

[Pipeline:forward]
	assets         = scene;
	descriptorsets = forward;
	shader         = forward;

[RenderPass:forward]
	pipelines      = forward;
	depth          = true;
	clearcolor     = 0.5 0.5 0.5 1.0;
	cleardepth     = 1;
	outputs        = swapchain;