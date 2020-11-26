[DescriptorSet:_]
	textures = $image:compute;

[Pipeline:_]
	type = none;
	descriptorsets = _;

[RenderPass:mipmap]
	dependencies = $dependency;
	pipelines = _;