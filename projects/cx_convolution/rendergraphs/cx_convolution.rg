[DescriptorSet:output_aperture_cx]
	textures = aperture_cx:allgraphics;

[DescriptorSet:output_aperture_cx_filtered]
	textures = aperture_cx_filtered:allgraphics;

[Image:aperture_cx]
	size = 512 512;
	format = rg32;

[Image:aperture_cx_filtered]
	size = 512 512;
	format = rg32;

[Module:aperture] path = modules/paintable_aperture.rg;
	[Image:aperture/aperture]
		size   = 512 512;
		levels = all;

# [Buffer:perlin_settings]
# [Module:heightfield_generator] path = modules/compute.rg;
# 	shaderpath = shaders/perlin_noise.comp.spv;

# 	[DescriptorSet:heightfield_generator/desc]
# 		ubos          = perlin_settings:compute;
# 		storageimages = aperture:compute;

[Module:mipmaps] path = modules/mipmaps.rg;
	image = aperture/aperture;

[Module:init] path = modules/compute.rg;
	shaderpath = shaders/ias_init.comp.spv;
	dependency = mipmaps/mipmap;

	[DescriptorSet:init/desc]
		textures      = aperture/aperture<0>:compute;
		storageimages = aperture_cx:compute;

[Module:update] path = modules/compute.rg;
	shaderpath = shaders/ias_update.comp.spv;

	[DescriptorSet:update/desc]
		textures      = aperture_cx_filtered:compute;
		storageimages = aperture_cx:compute;

	[RenderPass:update/rp]
		enabled = false;

[Module:cdf_images] path = modules/cdf_images.rg;
	[Image:cdf_images/pdf]
		size = 512 512;

[Module:aperture_wavefront_pdf] path = modules/cx_to_radiance.rg;
	dependency = init/rp update/rp;
	cx         = aperture_cx:compute;
	radiance   = cdf_images/pdf:compute;

[Module:cdf_computation] path = modules/compute_cdf.rg;
	dependency     = aperture_wavefront_pdf/compute/rp;
	pdf_image      = cdf_images/pdf;
	cdf_image      = cdf_images/cdf;
	tmp_cdf_image  = cdf_images/cdf_tmp;

[Buffer:kernel_settings]
[Buffer:common_state]

[Module:kernel_test] path = modules/compute.rg;
	shaderpath = shaders/cx_convolution.comp.spv;
	dependency = cdf_computation/cdf_v/rp;

	[DescriptorSet:kernel_test/desc]
		ubos = common_state:compute
		       kernel_settings:compute
		       waveoptic_settings:compute;

		textures      = aperture_cx:compute
		                cdf_images/cdf:compute
		                cdf_images/pdf:compute;
		storageimages = aperture_cx_filtered:compute;


		storagebuffers = lights:compute
		                 spectral_lights:compute
		                 aperture_settings:compute;

[Buffer:radiance_settings]  hostvisible = true;
[Buffer:aperture_settings]  hostvisible = true;
[Buffer:waveoptic_settings] hostvisible = true;

[Buffer:lights]             hostvisible = true;
[Buffer:spectral_lights]    hostvisible = true;

[Image:radiance]
	format                       = rgba32;
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;

[Module:cx_to_radiance] path = modules/cx_to_radiance.rg;
	dependency = kernel_test/rp;
	cx         = aperture_cx_filtered:compute;
	radiance   = radiance:compute;

[Image:accumulation]
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba32;
	transfer_source              = true;

[Module:accumulation] path = modules/xma.rg;
	dependency = cx_to_radiance/compute/rp;

	[DescriptorSet:accumulation/compute/desc]
		ubos          = common_state:compute;
		storageimages = radiance:compute accumulation:compute;

[Module:tonemapping] path = modules/tonemapping.rg;
	dependency = accumulation/compute/rp;

	[DescriptorSet:tonemapping/compute/desc]
		storageimages = accumulation:compute imgui/output:compute;

######## Imgui output
[Module:imgui] path = modules/imgui.rg;
	final_pass = tonemapping/compute/rp;