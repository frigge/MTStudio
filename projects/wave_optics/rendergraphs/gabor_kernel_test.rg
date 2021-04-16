[Image:heightfield]
	size = 1024 1024;
	format = r32;

[DescriptorSet:output_heightfield]
	textures = heightfield:allgraphics;

[Image:heightfield_cx]
	size = 1024 1024;
	format = rg32;

[Buffer:perlin_settings]
[Include:heightfield_generator] path = modules/compute.rg;
	shaderpath = shaders/perlin_noise.comp.spv;

	[DescriptorSet:heightfield_generator/desc]
		ubos          = perlin_settings:compute;
		storageimages = heightfield:compute;

[Buffer:gabor_settings]

[Include:gabor_kernel_test] path = modules/compute.rg;
	shaderpath = shaders/gabor_kernel_test.comp.spv;
	dependency = heightfield_generator/rp;

	[DescriptorSet:gabor_kernel_test/desc]
		ubos          = gabor_settings:compute;
		storageimages = heightfield:compute heightfield_cx:compute imgui/output:compute;

######## Imgui output
[Include:imgui] path = modules/imgui.rg;
	final_pass = gabor_kernel_test/rp;