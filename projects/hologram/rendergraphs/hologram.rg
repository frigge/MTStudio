[Module:scene_geometry] path = modules/geometry.rg;

[Shader:vert] path = shaders/forward.vert.spv;
[Shader:frag] path = shaders/forward.frag.spv;

[Buffer:lights]       hostvisible = true;
[Buffer:common_state] hostvisible = true;

[Module:spectral_settings] path = modules/spectral_settings.rg;

[Image:aperture]
	format = r32;
	size = 1024 1024;

[Image:speckle_accumulation]
	per_swapchain_image          = false;
	inherit_swapchain_resolution = false;
	format                       = rgba32;
	transfer_destination         = true;
	size                         = 1024 1024;

[DescriptorSet:output_speckle_accumulation]
	textures = speckle_accumulation:allgraphics;

[Module:gbuffer] path = modules/gbuffer.rg;
	asset = scene_geometry/scene;
	[Shader:gbuffer/frag]
		path = shaders/gbuffer_no_textures.frag.spv;

	[DescriptorSet:gbuffer/desc]
		ubos           = scene_geometry/vp:allgraphics
		                 common_state:vertex;
		storagebuffers = scene_geometry/transformations:allgraphics;

[Module:hologram_cdf_images] path = modules/cdf_images.rg;
	[Image:hologram_cdf_images/pdf]
		inherit_swapchain_resolution = true;

	[Image:hologram_cdf_images/cdf]
		inherit_swapchain_resolution = true;

	[Image:hologram_cdf_images/cdf_tmp]
		inherit_swapchain_resolution = true;

[Module:hologram_geometry_pdf] path = modules/compute.rg;
	shaderpath = shaders/pdf_from_visible_geometry.comp.spv;
	dependency = gbuffer/gbuffer;

	[DescriptorSet:hologram_geometry_pdf/desc]
		storageimages = gbuffer/normal:compute
		                hologram_cdf_images/pdf:compute;

[Module:compute_hologram_geometry_cdf] path = modules/compute_cdf.rg;
	pdf_image     = hologram_cdf_images/pdf;
    cdf_image     = hologram_cdf_images/cdf;
	tmp_cdf_image = hologram_cdf_images/cdf_tmp;
	dependency    = hologram_geometry_pdf/rp;

[Module:speckle] path = modules/compute.rg;
	shaderpath = shaders/speckle_aperture.comp.spv;
	dependency = compute_hologram_geometry_cdf/cdf_v/rp;

	[DescriptorSet:speckle/desc]
		ubos           = scene_geometry/vp:compute #0
		                 common_state:compute
		                 spectral_settings/waveoptic_settings:compute;
		storagebuffers = lights:compute
		                 spectral_settings/spectral_lights
						 spectral_settings/aperture_settings:compute; #5
		storageimages  = gbuffer/position:compute
		                 gbuffer/normal:compute
		                 speckle_accumulation:compute
						 imgui/output:compute
		                 hologram_cdf_images/pdf:compute; #10
		textures       = hologram_cdf_images/cdf:compute;

######## Imgui output
## Buffers for the GUI itself
[Module:imgui] path = modules/imgui.rg;
	final_pass = speckle/rp;