[Module:fft_images] path = modules/fft_images.rg;
	width  = 1024;
	height = 1024;

[Buffer:io_buffer]
[Buffer:settings]

[DescriptorSet:output_fft_in]
	textures = fft_images/in:allgraphics;

[DescriptorSet:aperture]
	textures = fft_images/in:allgraphics;

[RenderPass:init]

[Module:copy_in] path = modules/fft_copy_image_to_buffer.rg;
	fft_input  = fft_images/in;
	io_buffer  = io_buffer;
	dependency = init;

[Module:fft_test] path = modules/fft_computation.rg;
	dependency = copy_in/fft_in/rp;
	io_buffer  = io_buffer;
	image      = fft_images/in;

[Module:propagation] path = modules/compute.rg;
	[Shader:propagation/shader]
		path = shaders/propagation.comp.spv;

	[DescriptorSet:propagation/desc]
		storagebuffers = io_buffer:compute;
		ubos           = settings:compute;

	[RenderPass:propagation/rp]
		dependencies = fft_test/fft_pass;

[Module:ifft_test] path = modules/ifft_computation.rg;
	io_buffer  = io_buffer;
	image      = fft_images/out;
	dependency = propagation/rp;
	# dependency = fft_test/fft_pass;

[Module:copy_out] path = modules/fft_copy_image_from_buffer.rg;
	fft_output = fft_images/out;
	io_buffer  = io_buffer;
	dependency = ifft_test/fft_pass;

[DescriptorSet:output_fft_out]
	textures = fft_images/out:allgraphics;

[Module:imgui] path = modules/imgui.rg;
	final_pass = copy_out/fft_out/rp;

