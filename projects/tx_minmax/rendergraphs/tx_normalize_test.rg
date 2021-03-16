[Image:random_tex]
	size = 2048 2048;
	format = r32;
	levels = full;

[Module:normalize] path = tx_normalize.rg;
	image_in = random_tex;
	image_out = normalized_tex;

[Image:normalized_tex]
	size = 1024 1024;
	format = r32;
	per_swapchain_image = true;

[DescriptorSet:output_result]
	textures = normalized_tex:allgraphics;

[Module:imgui] path = modules/imgui.rg;
    final_pass = normalize/normalize/rp;
