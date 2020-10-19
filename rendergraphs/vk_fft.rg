[Image:fft_in]
	size = 2048 2048;
	format = r32;

[Image:fft_out]
	size = 2048 2048;
	format = rgba32;

[Image:ifft_out]
	size = 2048 2048;
	format = rgba32;

[DescriptorSet:output_fft_in]
	textures = fft_in:allgraphics;

[DescriptorSet:fft_in]
	textures = fft_in:allgraphics;

[DescriptorSet:output_ifft_in]
	textures = ifft_out:allgraphics;

[Module:fft_test] path = modules/fft_computation.rg;
	fft_input  = fft_in;
	fft_output = fft_out;

[Module:ifft_test] path = modules/ifft_computation.rg;
	fft_input  = fft_out;
	fft_output = ifft_out;

	[RenderPass:ifft_test/intern/fft_in/rp]
		dependencies = fft_test/intern/fft_out/rp;

[DescriptorSet:output_fft_out]
	textures = fft_out:allgraphics;

[Module:imgui] path = modules/imgui.rg;
	final_pass = ifft_test/intern/fft_out/rp;

