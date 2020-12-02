######## Common resources
[Module:scene_geometry] path = modules/geometry.rg;

[Buffer:common_state] hostvisible = true;
[Buffer:lights]       hostvisible = true;

[Image:radiance]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

####### Waveoptics resources
[Image:phase_accumbuffer]
	arraysize					 = 8;
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba16;

[Module:aperture] path = modules/paintable_aperture.rg;

[Image:aperture_cx]
	size = 512 512;
	format = rg32;

[Image:aperture_cx_filtered]
	size = 512 512;
	levels = 2;
	format = rg32;

[DescriptorSet:output_aperture_cx]
	textures = aperture_cx:allgraphics;

[DescriptorSet:output_aperture_cx_filtered]
	textures = aperture_cx_filtered:allgraphics;

[Module:init] path = modules/compute.rg;
	shaderpath = shaders/ias_init.comp.spv;

	[DescriptorSet:init/desc]
		textures      = aperture/aperture:compute;
		storageimages = aperture_cx:compute;

[Module:update] path = modules/compute.rg;
	shaderpath = shaders/ias_update.comp.spv;

	[DescriptorSet:update/desc]
		textures      = aperture_cx_filtered:compute;
		storageimages = aperture_cx:compute;

	[RenderPass:update/rp]
		enabled = false;

[Module:spectral_settings] path = modules/spectral_settings.rg;

[Module:gbuffer] path = modules/gbuffer.rg;
    asset = scene_geometry/scene;

	[DescriptorSet:gbuffer/desc]
		ubos           = scene_geometry/vp:allgraphics
		                 common_state:allgraphics;
		storagebuffers = scene_geometry/transformations:allgraphics;

	[Shader:gbuffer/frag]
		path = shaders/gbuffer_no_textures.frag.spv;

# [Module:hologram_recording] path = modules/hologram_recording.rg;
# 	scene_module      = scene_geometry;
# 	common_state      = common_state;
# 	settings          = waveoptic_settings;
# 	aperture_settings = aperture_settings;
# 	aperture          = aperture;
# 	deferred_output   = radiance;
# 	lights            = lights;

# [RenderPass:gbuffer/gbuffer]
	# pipelines = hologram_recording/gbuffer_wire/pipeline;

[Module:cx_convolution] path = modules/cx_convolution.rg;
	size               = 512;
	cx                 = aperture_cx:compute;
	cx_filtered        = aperture_cx_filtered<1>;
	waveoptic_settings = spectral_settings/waveoptic_settings;
	spectral_lights    = spectral_settings/spectral_lights;
	settings           = spectral_settings/aperture_settings;
	lights             = lights;
	common_state       = common_state;

[Module:aperture_cdf_images] path = modules/cdf_images.rg;

[Module:aperture_pdf] path = modules/compute.rg;
	shaderpath  = shaders/sobel.comp.spv;

	[DescriptorSet:aperture_pdf/desc]
		storageimages = aperture/aperture:compute
		                aperture_cdf_images/pdf:compute;

[Module:aperture_cdf] path = modules/compute_cdf.rg;
	pdf_image     = aperture_cdf_images/pdf;
	cdf_image     = aperture_cdf_images/cdf;
	tmp_cdf_image = aperture_cdf_images/cdf_tmp;

	[RenderPass:aperture_cdf/cdf_u/rp]
		dependencies = aperture_pdf/rp;

[Module:aperture_diffraction] path = modules/compute.rg;
	shaderpath = shaders/aperture_diffraction.comp.spv;

	[RenderPass:aperture_diffraction/rp]
		dependencies = gbuffer/gbuffer
		               # aperture_cdf/cdf_v/rp
					   init/rp
					   # cx_convolution/kernel/rp
					   cx_convolution/filter/rp;

	[DescriptorSet:aperture_diffraction/desc]
		ubos           = scene_geometry/vp:compute
		                 common_state:compute
		                 spectral_settings/waveoptic_settings:compute
						 cx_convolution/kernel_settings:compute;
		storagebuffers = lights:compute
		                 spectral_settings/spectral_lights:compute
						 spectral_settings/aperture_settings:compute;
		storageimages  = phase_accumbuffer:compute
		                 radiance:compute;
		textures       = gbuffer/position:compute
		                 gbuffer/normal:compute
		                 aperture_cdf_images/pdf:compute
		                 aperture_cdf_images/cdf:compute
		                 aperture_cx_filtered:compute;

######### Output
[Module:output] path = modules/accumulation_tonemapping.rg;
    render_after   = aperture_diffraction/rp;
	input_radiance = radiance;
	output         = imgui/output;
	common_state   = common_state;
	gbuffer        = gbuffer;
	scene_module   = scene_geometry;

######## Imgui output
[Module:imgui] path = modules/imgui.rg;
	final_pass = output/overlay/rp;
