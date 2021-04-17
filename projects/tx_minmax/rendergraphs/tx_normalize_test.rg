[Image:random_tex]
	size = 2048 2048;
	format = r32;
	transfer_source = true;
	transfer_destination = true;

[Image:evaluation_buffer]
    size = 2048 2048;
    format = rgba32;
    levels = full;
    transfer_destination = true;
    sampled = true;

[Include:normalize] path = tx_normalize.rg;
	image_in = random_tex;
    buffer_image = evaluation_buffer;
	image_out = normalized_result;

[Image:normalized_result]
	size = 2048 2048;
	format = rgba32;

[DescriptorSet:output_normalized]
    textures = normalized_result:allgraphics;

[DescriptorSet:output_evaluation_buffer]
    textures = evaluation_buffer:allgraphics;

[Include:imgui] path = modules/imgui.rg;
    final_pass = normalize/normalize/rp;
