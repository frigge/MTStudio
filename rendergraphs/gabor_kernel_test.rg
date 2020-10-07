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
	[Shader:heightfield_generator/shader] path = shaders/perlin_noise.comp.spv;
	[DescriptorSet:heightfield_generator/desc]
		ubos          = perlin_settings:compute;
		storageimages = heightfield:compute;

[Buffer:gabor_settings]

[Module:gabor_kernel_test] path = modules/compute.rg;
	[Shader:gabor_kernel_test/shader] path = shaders/gabor_kernel_test.comp.spv;

	[DescriptorSet:gabor_kernel_test/desc]
		ubos          = gabor_settings:compute;
		storageimages = heightfield:compute heightfield_cx:compute imgui/output:compute;

	[RenderPass:gabor_kernel_test/rp]
		dependencies = heightfield_generator/rp;

######## Imgui output
[Module:imgui] path = modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = gabor_kernel_test/rp;