[Image:heightfield]
	size = 1024 1024;
	format = r32;

[DescriptorSet:output_heightfield]
	textures = heightfield:allgraphics;



[Buffer:perlin_settings]
[Include:heightfield_generator] path = modules/compute.rg;
	shaderpath = shaders/perlin_noise.comp.spv;

	[DescriptorSet:heightfield_generator/desc]
		ubos          = perlin_settings:compute;
		storageimages = heightfield:compute;

[Include:hamming_window] path = modules/compute.rg;
    shaderpath = shaders/hamming_window.comp.spv;
    dependency = heightfield_generator/rp;
    [DescriptorSet:hamming_window/desc]
        storageimages = heightfield:compute;

######## Imgui output
[Include:imgui] path = modules/imgui.rg;
	final_pass = hamming_window/rp;