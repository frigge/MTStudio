[Shader:raymarcher]
	path = shaders/raymarcher.comp.spv;

[DescriptorSet:raymarcher]

[Pipeline:raymarcher]
	type           = compute;
	descriptorsets = raymarcher;
	shaders        = raymarcher:compute:main;

[RenderPass:raymarcher]
	pipelines = raymarcher;
