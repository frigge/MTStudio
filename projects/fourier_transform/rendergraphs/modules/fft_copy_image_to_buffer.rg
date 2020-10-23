[Module:fft_in] path = compute.rg;
	[Shader:fft_in/shader] path = shaders/fft_copy_to_io.comp.spv;

	[DescriptorSet:fft_in/desc]
		storageimages  = $fft_input:compute;
		storagebuffers = $io_buffer:compute;