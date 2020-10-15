# Aliases
#
# fft_input	Image containing input data for fft.
# fft_output	Image where output is to be written, same resolution as fft_input

[Buffer:fft_io]
	hostvisible		= true;
	per_swapchain_image	= true;

[Module:copy_to_io] path = compute.rg;
	[Shader:copy_to_io/shader] path = shaders/fft_copy_to_io.comp.spv;

	[DescriptorSet:copy_to_io/desc]
		storageimages	= $fft_input:compute;
		storagebuffers	= fft_io:compute;

[RenderPass:ifft_pass]
	dependencies = copy_to_io/rp;

[Module:write_image] path = compute.rg;
	[Shader:write_image/shader] path = shaders/fft_copy_from_io.comp.spv;

	[DescriptorSet:write_image/desc]
		storagebuffers	= fft_io:compute;
		storageimages	= $fft_output:compute;
	[RenderPass:write_image/rp]
		dependencies	= ifft_pass;
