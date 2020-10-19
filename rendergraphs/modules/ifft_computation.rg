[Module:intern] path = fft_computation_intern.rg;
	fft_input  = $fft_input;
	fft_output = $fft_output;
	fft_pass   = ifft_pass;

[RenderPass:ifft_pass]
	dependencies = intern/fft_in/rp;
