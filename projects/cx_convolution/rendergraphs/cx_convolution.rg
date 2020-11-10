[Image:heightfield]
	size = 1024 1024;
	format = r32;

[DescriptorSet:output_heightfield]
	textures = heightfield:allgraphics;

[Image:heightfield_cx]
	size = 1024 1024;
	format = rg32;

[Buffer:perlin_settings]
[Module:heightfield_generator] path = modules/compute.rg;
	shaderpath = shaders/perlin_noise.comp.spv;

	[DescriptorSet:heightfield_generator/desc]
		ubos          = perlin_settings:compute;
		storageimages = heightfield:compute;

[Buffer:kernel_settings]

[Module:kernel_test] path = modules/compute.rg;
	shaderpath = shaders/cx_convolution.comp.spv;
	dependency = heightfield_generator/rp;

	[DescriptorSet:kernel_test/desc]
		ubos          = kernel_settings:compute;
		storageimages = heightfield:compute heightfield_cx:compute imgui/output:compute;

######## Imgui output
[Module:imgui] path = modules/imgui.rg;
	final_pass = kernel_test/rp;