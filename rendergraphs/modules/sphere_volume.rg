[Shader:sphere]
	path = shaders/sphere_volume.comp.spv;

[DescriptorSet:sphere]

[Pipeline:sphere]
	type           = compute;
	descriptorsets = sphere;
	shaders        = sphere:compute:main;

[RenderPass:sphere]
	pipelines = sphere;
	