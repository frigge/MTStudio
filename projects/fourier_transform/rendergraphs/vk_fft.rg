[Image:aperture]
	size                 = 1024 1024;
	format               = r32;
	transfer_destination = true;

[Module:fft_images] path = modules/fft_images.rg;
	width  = 1024;
	height = 1024;

	[Image:fft_images/in]
		# levels               = all;
		transfer_destination = true;
		transfer_source      = true;

[Buffer:io_buffer]
[Buffer:settings]

[DescriptorSet:output_fft_in]
	textures = fft_images/in:allgraphics;

[DescriptorSet:aperture]
	textures = aperture:allgraphics;

[DescriptorSet:init_desc]
	textures      = aperture:compute fft_images/out:compute;
	storageimages = fft_images/in:compute;

[Module:init] path = modules/compute.rg;
	shaderpath = shaders/ias_init.comp.spv;

	[DescriptorSet:init/desc]
		textures      = aperture:compute;
		storageimages = fft_images/in<0>:compute;

[Module:update] path = modules/compute.rg;
	shaderpath = shaders/ias_update.comp.spv;

	[DescriptorSet:update/desc]
		textures      = fft_images/out:compute;
		storageimages = fft_images/in<0>:compute;

	[RenderPass:update/rp]
		enabled = false;

[Buffer:fft_copy_settings]

# [Module:mip] path = modules/mipmaps.rg;
# 	image      = fft_images/in;
# 	dependency = init/rp update/rp;

[Image:tmp]
	size                 = 1024 1024;
	format               = rg32;
	transfer_destination = true;

[DescriptorSet:output_tmp] textures = tmp:allgraphics;

[Module:zero_padding] path = modules/zero_padding.rg;
	dependency = init/rp update/rp;
	in_image   = fft_images/in;
	out_image  = tmp;

[Module:copy_in] path = modules/fft_copy_image_to_buffer.rg;
	fft_input  = tmp;
	io_buffer  = io_buffer;
	dependency = zero_padding/zero_pad;
	# dependency = mip/mipmap;
	# dependency = init/rp update/rp;
	settings   = fft_copy_settings;

[Module:fft_test] path = modules/fft_computation.rg;
	dependency = copy_in/fft_in/rp;
	io_buffer  = io_buffer;
	image      = fft_images/in;

[Module:lowpass] path = modules/compute.rg;
	shaderpath = shaders/f_lowpass.comp.spv;
	dependency = fft_test/fft_pass;

	[DescriptorSet:lowpass/desc]
		storagebuffers = io_buffer:compute;
		ubos           = settings:compute;

[Module:propagation] path = modules/compute.rg;
	shaderpath = shaders/f_propagation.comp.spv;
	dependency = lowpass/rp;

	[DescriptorSet:propagation/desc]
		storagebuffers = io_buffer:compute;
		ubos           = settings:compute;

[Module:ifft_test] path = modules/ifft_computation.rg;
	io_buffer  = io_buffer;
	image      = tmp;
	# dependency = lowpass/rp;
	dependency = propagation/rp;
	# dependency = fft_test/fft_pass;

[Module:copy_out] path = modules/fft_copy_image_from_buffer.rg;
	fft_output = tmp;
	io_buffer  = io_buffer;
	dependency = ifft_test/fft_pass;
	# dependency = copy_in/fft_in/rp;
	settings   = fft_copy_settings;

[Module:upscale] path = modules/upscale.rg;
	dependency   = copy_out/fft_out/rp;
	input_image  = tmp;
	output_image = fft_images/out;

[Buffer:radiance_settings]

[Module:cx_to_radiance] path = modules/compute.rg;
	shaderpath = shaders/cx_to_radiance.comp.spv;
	dependency = upscale/upscale;

	[DescriptorSet:cx_to_radiance/desc]
		textures      = fft_images/out:compute;
		storageimages = imgui/output:compute;
		ubos          = radiance_settings:compute;

[DescriptorSet:output_fft_out]
	textures = fft_images/out:allgraphics;

[Module:imgui] path = modules/imgui.rg;
	final_pass = cx_to_radiance/rp;

