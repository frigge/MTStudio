# Aliases
#
# fft_input	Image containing input data for fft.
# fft_output	Image where output is to be written, same resolution as fft_input

[Buffer:fft_io]
	transfer_destination = true;
	transfer_source      = true;
	hostvisible          = true;
	per_swapchain_image  = true;

[Module:fft_in] path = compute.rg;
	[Shader:fft_in/shader] path = shaders/fft_copy_to_io.comp.spv;

	[DescriptorSet:fft_in/desc]
		storageimages  = $fft_input:compute;
		storagebuffers = fft_io:compute;

[RenderPass:fft_pass]
	dependencies = fft_in/rp;

[Module:fft_out] path = compute.rg;
	[Shader:fft_out/shader] path = shaders/fft_copy_from_io.comp.spv;

	[DescriptorSet:fft_out/desc]
		storagebuffers = fft_io:compute;
		storageimages  = $fft_output:compute;

	[RenderPass:fft_out/rp]
		dependencies = fft_pass;
