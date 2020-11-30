[Buffer:perlin_settings]
	hostvisible = true;

[Module:perlin] path = modules/compute.rg;
	shaderpath = shaders/perlin_noise.comp.spv;

	[DescriptorSet:perlin/desc]
		ubos = perlin_settings:compute;
		storageimages = imgui/output:compute;

######## Imgui output
[Module:imgui] path = modules/imgui.rg;
	final_pass = perlin/rp;