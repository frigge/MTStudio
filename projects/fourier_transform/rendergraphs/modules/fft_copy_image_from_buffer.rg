[Include:fft_out] path = compute.rg;
	shaderpath = shaders/fft_copy_from_io.comp.spv;
	dependency = $dependency;

	[DescriptorSet:fft_out/desc]
		storageimages  = $fft_output:compute;
		storagebuffers = $io_buffer:compute;
		ubos           = $settings:compute;
