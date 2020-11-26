[Module:compute] path = compute.rg;
	shaderpath = shaders/cx_to_radiance.comp.spv;
	dependency = $dependency;

	[DescriptorSet:compute/desc]
		textures      = $cx;
		storageimages = $radiance;
		# ubos          = radiance_settings:compute;