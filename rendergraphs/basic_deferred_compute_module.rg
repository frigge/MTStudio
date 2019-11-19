[Shader:deferred_compute]
	path = shaders/basic_deferred.comp.spv;

[DescriptorSet:deferred_compute]

[Pipeline:deferred_compute]
	type           = compute;
	descriptorsets = deferred_compute;
	shaders        = deferred_compute:compute:main;

[RenderPass:deferred_compute]
	pretransitions  = output: shaderreadonlyoptimal -> general;
	posttransitions = output: general -> shaderreadonlyoptimal;
	pipelines       = deferred_compute;
	depth           = false;
