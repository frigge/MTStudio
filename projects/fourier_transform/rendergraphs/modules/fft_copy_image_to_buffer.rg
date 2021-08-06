[Include:fft_in] path = compute.rg;
	shaderpath = shaders/fft_copy_to_io.comp.spv;
	dependency = $dependency;

	[DescriptorSet:fft_in/desc]
		textures       = $fft_input:compute;
		storagebuffers = $io_buffer:compute;
		ubos           = $settings:compute;