[DescriptorSet:output_heightfield_cx]
	textures = heightfield_cx:allgraphics;

[Image:heightfield_cx]
	size = 256 256;
	format = rg32;

[Module:aperture] path = modules/paintable_aperture.rg;

# [Buffer:perlin_settings]
# [Module:heightfield_generator] path = modules/compute.rg;
# 	shaderpath = shaders/perlin_noise.comp.spv;

# 	[DescriptorSet:heightfield_generator/desc]
# 		ubos          = perlin_settings:compute;
# 		storageimages = aperture:compute;


[Buffer:kernel_settings]

[Module:kernel_test] path = modules/compute.rg;
	shaderpath = shaders/cx_convolution.comp.spv;

	[DescriptorSet:kernel_test/desc]
		textures      = aperture/aperture:compute;
		storageimages = heightfield_cx:compute;

		ubos = kernel_settings:compute
		       waveoptic_settings:compute;

		storagebuffers = lights:compute
		                 spectral_lights:compute
		                 aperture_settings:compute;

[Buffer:radiance_settings]  hostvisible = true;
[Buffer:aperture_settings]  hostvisible = true;
[Buffer:spectral_lights]    hostvisible = true;
[Buffer:waveoptic_settings] hostvisible = true;

[Buffer:lights]             hostvisible = true;

[Module:cx_to_radiance] path = modules/compute.rg;
	shaderpath = shaders/cx_to_radiance.comp.spv;
	dependency = kernel_test/rp;

	[DescriptorSet:cx_to_radiance/desc]
		textures      = heightfield_cx:compute;
		storageimages = imgui/output:compute;
		ubos          = radiance_settings:compute;

######## Imgui output
[Module:imgui] path = modules/imgui.rg;
	final_pass = cx_to_radiance/rp;