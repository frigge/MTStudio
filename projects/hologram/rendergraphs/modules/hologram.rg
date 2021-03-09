[Module:rays]    path = modules/rt_rays.rg;
[Module:gbuffer] path = modules/multi_viewport_gbuffer.rg;
	asset = scene_geometry/scene;
	rays  = rays;

	[Pipeline:gbuffer/pipeline]
	    descriptorsets = $scene_geometry/common_state
						 gbuffer/desc;

    [DescriptorSet:gbuffer/desc]
        storagebuffers = gbuffer/viewports:allgraphics
      	                 scene_geometry/transformations:allgraphics;

[Module:hologram_cdf_images] path = modules/cdf_images.rg;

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
	shaderpath = shaders/hologram_speckle_accumulation.comp.spv;
	dependency = compute_hologram_geometry_cdf/cdf_v/rp;

	[DescriptorSet:speckle/desc]
		ubos           = $scene_geometry/vp:compute #0
		                 $common_state:compute
		                 $spectral_settings/waveoptic_settings:compute;
		storagebuffers = $lights:compute
		                 $spectral_settings/spectral_lights:compute
						 $spectral_settings/aperture_settings:compute; #5
		textures	   = gbuffer/position:compute
		                 gbuffer/normal:compute; # 7
		storageimages  = $speckle_accumulation:compute
		                 hologram_cdf_images/pdf:compute 
						 $sampled_positions:compute; #10
		textures       = hologram_cdf_images/cdf:compute;