[Image:specle]
	transfer_destination = true;

[DescriptorSet:output_specle_original]
	textures = specle:allgraphics;
[Buffer:fft_buffer]
	hostvisible = true;

[Module:fft_data_prep] path = modules/compute.rg;
	[Shader:fft_data_prep/shader] path = shaders/fft_data_prep.comp.spv;

	[DescriptorSet:fft_data_prep/desc]
		textures = specle:compute;
		storagebuffers = fft_buffer:compute;

[RenderPass:fft_pass]
	dependencies = fft_data_prep/rp;

[Buffer:present_settings]
	size = 8;
	hostvisible = true;

[Module:fft_present] path = modules/compute.rg;
	[Shader:fft_present/shader] path = shaders/fft_present.comp.spv;

	[DescriptorSet:fft_present/desc]
		storagebuffers = fft_buffer:compute;
		storageimages = specle_out:compute;
		storagebuffers = present_settings:compute;
	[Pipeline:fft_present/pipe]
		pushconstants = 8:compute;
	[RenderPass:fft_present/rp]
		dependencies = fft_pass;

[Image:specle_out]
	size = 2048 2048;
	format = rgba32;
[DescriptorSet:output_specle_processed]
	textures = specle_out:allgraphics;

[Module:imgui] path = modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = fft_present/rp;

	[Image:imgui/output]
		transfer_source = true;

