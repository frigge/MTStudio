[Include:cdf_u] path = compute.rg;
	shaderpath = shaders/compute_cdf_u.comp.spv;
	dependency = $dependency;

	[DescriptorSet:cdf_u/desc]
		textures      = $pdf_image:compute;
		storageimages = $tmp_cdf_image:compute $cdf_image:compute;

	[Pipeline:cdf_u/pipe]
		pushconstants = 4:compute; #invocation 32bit int
		shaders       = cdf_u/shader:compute:main;

[Include:cdf_v] path = compute.rg;
	shaderpath = shaders/compute_cdf_v.comp.spv;
	dependency = cdf_u/rp;

	[DescriptorSet:cdf_v/desc]
		storageimages = $tmp_cdf_image:compute $cdf_image:compute;

	[Pipeline:cdf_v/pipe]
		pushconstants = 4:compute; #invocation 32bit int
