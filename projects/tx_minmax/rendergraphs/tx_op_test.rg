[Image:random_tex]
	size = 2048 2048;
	format = r32;
	per_swapchain_image = true;
	levels = full;

[Buffer:output_val]
	size = 4;

[Module:test_minmax] path = tx_sum.rg;
    image_in = random_tex;
	buffer_out = output_val;

[DescriptorSet:output_result]
	textures = random_tex:allgraphics;

[Module:imgui] path = modules/imgui.rg;
    final_pass = test_minmax/texture_sum/rp;
