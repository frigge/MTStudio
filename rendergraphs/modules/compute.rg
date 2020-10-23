[Shader:shader]
	path = $shaderpath;

[DescriptorSet:desc]

[Pipeline:pipe]
	type           = compute;
	descriptorsets = desc;
	shaders        = shader:compute:main;

[RenderPass:rp]
	pipelines    = pipe;
	dependencies = $dependency;
	