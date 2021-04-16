[Buffer:perlin_settings]
	hostvisible = true;

[Include:perlin] path = modules/compute.rg;
	shaderpath = shaders/perlin_noise.comp.spv;

	[DescriptorSet:perlin/desc]
		ubos = perlin_settings:compute;
		storageimages = imgui/output:compute;

######## Imgui output
[Include:imgui] path = modules/imgui.rg;
	final_pass = perlin/rp;