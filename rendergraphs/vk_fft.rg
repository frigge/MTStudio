[Image:specle]
	transfer_destination = true;

[DescriptorSet:output_specle_original]
	textures = specle:allgraphics;

[Module:fft_test] path = modules/fft_computation.rg;
	fft_input = specle;
	fft_output = specle_out;

[Image:specle_out]
	size = 2048 2048;
	format = rgba32;
[DescriptorSet:output_specle_processed]
	textures = specle_out:allgraphics;

[Module:imgui] path = modules/imgui.rg;
	final_pass = fft_test/write_image/rp;

