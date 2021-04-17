[Include:compute_module] path = compute.rg;
	shaderpath = shaders/cx_to_radiance.comp.spv;
	dependency = $dependency;

	[DescriptorSet:compute_module/desc]
		textures      = $cx;
		storageimages = $radiance;
		# ubos          = radiance_settings:compute;
