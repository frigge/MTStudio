[Image:aperture]
	size = 1024 1024;
	format = r32;

[DescriptorSet:aperture]
	textures = aperture:allgraphics;

[DescriptorSet:output_aperture]
	textures = aperture:allgraphics;

[DescriptorSet:output_heightfield_cx]
	textures = heightfield_cx:allgraphics;

[Image:heightfield_cx]
	size = 1024 1024;
	format = rg32;

# [Buffer:perlin_settings]
# [Module:heightfield_generator] path = modules/compute.rg;
# 	shaderpath = shaders/perlin_noise.comp.spv;

# 	[DescriptorSet:heightfield_generator/desc]
# 		ubos          = perlin_settings:compute;
# 		storageimages = aperture:compute;

[Buffer:kernel_settings]

[Module:kernel_test] path = modules/compute.rg;
	shaderpath = shaders/cx_convolution.comp.spv;
	# dependency = heightfield_generator/rp;

	[DescriptorSet:kernel_test/desc]
		ubos          = kernel_settings:compute;
		storageimages = aperture:compute heightfield_cx:compute imgui/output:compute;

[Buffer:radiance_settings]

[Module:cx_to_radiance] path = modules/compute.rg;
	shaderpath = shaders/cx_to_radiance.comp.spv;
	dependency = kernel_test/rp;

	[DescriptorSet:cx_to_radiance/desc]
		textures      = heightfield_cx:compute;
		storageimages = imgui/output:compute;
		ubos          = radiance_settings:compute;

######## Imgui output
[Module:imgui] path = modules/imgui.rg;
	final_pass = kernel_test/rp;