[Image:fft_in]
	size = 2048 2048;

[Image:fft_out]
	size = 2048 2048;
	format = rgba32;

[DescriptorSet:output_fft_in]
	textures = fft_in:allgraphics;

[Module:fft_test] path = modules/fft_computation.rg;
	fft_input = fft_in;
	fft_output = fft_out;

[DescriptorSet:output_fft_out]
	textures = fft_out:allgraphics;

[Module:imgui] path = modules/imgui.rg;
	final_pass = fft_test/intern/fft_out/rp;

