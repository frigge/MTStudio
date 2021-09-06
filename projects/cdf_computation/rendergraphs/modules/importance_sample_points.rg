[Include:compute] path = modules/compute.rg;
	dependency = $dependency;
	shaderpath = shaders/importance_sample_points.comp.spv;

	[Pipeline:compute/pipe]
		descriptorsets = compute/desc $cdf_images;

	[DescriptorSet:compute/desc]
		storagebuffers = $positions;