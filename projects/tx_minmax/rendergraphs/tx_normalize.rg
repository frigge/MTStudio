[Image:random_tex]
	size = 2048 2048;
	format = r32;
	levels = full;
	
[Buffer:upper_bound]
	size = 4;
	
[Buffer:lower_bound]
	size = 4;
	
[Module:min] path = tx_min.rg;
    image_in = random_tex;
	buffer_out = lower_bound;

[Module:max] path = tx_max.rg;
    image_in = random_tex;
	buffer_out = upper_bound;

[Module:normalize] path = modules/compute.rg;
    shaderpath = shaders/normalize_texture.comp.spv;
	dependency = min/texture_min/rp max/texture_max/rp; 

	[DescriptorSet:normalize/desc]
		textures = random_tex:compute;
		storageimages = normalized_tex:compute;
		storagebuffers = upper_bound:compute lower_bound:compute;

[Image:normalized_tex]
	size = 1024 1024;
	format = r32;
	per_swapchain_image = true;

[DescriptorSet:output_result]
	textures = normalized_tex:allgraphics;

[Module:imgui] path = modules/imgui.rg;
    final_pass = normalize/rp;
