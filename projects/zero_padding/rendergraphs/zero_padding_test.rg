[Image:heightfield]
	size = 1024 1024;
	format = r32;

[DescriptorSet:output_heightfield_in]
	textures = heightfield:allgraphics;

[DescriptorSet:output_heightfield_out]
	textures = heightfield_cx:allgraphics;

[Image:heightfield_cx]
	size = 1024 1024;
	format = rg32;

[Buffer:perlin_settings]
[Module:heightfield_generator] path = modules/compute.rg;
	shaderpath = shaders/perlin_noise.comp.spv;

	[DescriptorSet:heightfield_generator/desc]
		ubos          = perlin_settings:compute;
		storageimages = heightfield:compute;

[Module:zero_padding] path = modules/zero_padding.rg;
    in_image = heightfield;
    out_image = heightfield_cx;
    dependency = heightfield_generator/rp;

######## Imgui output
[Module:imgui] path = modules/imgui.rg;
	final_pass = zero_padding/zero_pad;