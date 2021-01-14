[Module:scene_geometry] path = modules/geometry.rg;

[Shader:vert] path = shaders/forward.vert.spv;
[Shader:frag] path = shaders/forward.frag.spv;

[Buffer:lights] hostvisible = true;
[Buffer:common_state] hostvisible = true;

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

	[RenderPass:compute_hologram_geometry_cdf/cdf_u/rp]
		dependencies = hologram_geometry_pdf/rp;

# [Module:specle] path = compute.rg;
# 	shaderpath = shaders/specle_aperture.comp.spv;
# 	dependency = compute_hologram_geometry_cdf/cdf_v/rp;

# 	[DescriptorSet:specle/desc]
# 		ubos           = hologram_geometry/vp:compute
# 		                 $common_state:compute
# 		                 $settings:compute;
# 		storagebuffers = $lights:compute $aperture_settings:compute;
# 		storageimages  = hologram_view/position:compute
# 		                 hologram_view/normal:compute
# 		                 specle_accumulation:compute
# 						 $aperture:compute
# 		                 hologram_cdf_images/pdf:compute;
# 		textures       = hologram_cdf_images/cdf:compute;

# 	[RenderPass:specle/rp]
# 		enabled = false;
######## Imgui output
## Buffers for the GUI itself
[Module:imgui] path = modules/imgui.rg;
	final_pass = compute_hologram_geometry_cdf/cdf_v/rp;