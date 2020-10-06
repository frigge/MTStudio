[Buffer:fft_buffer]
	hostvisible = true;
[RenderPass:fft_pass]


[Module:imgui] path = modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = fft_pass;

	[Image:imgui/output]
		transfer_source = true;

