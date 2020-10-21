[Module:fft_out] path = compute.rg;
	[Shader:fft_out/shader] path = shaders/fft_copy_from_io.comp.spv;

	[DescriptorSet:fft_out/desc]
		storageimages  = $fft_output:compute;
		storagebuffers = fft_io:compute;

	[RenderPass:fft_out/rp]
		dependencies = $dependency;
