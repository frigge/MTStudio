[Include:rays] path = modules/rt_rays.rg;
[Include:hits] path = modules/hits.rg;
[Include:gbuffer] path = modules/multi_viewport_gbuffer.rg;
	asset = scene_geometry/scene;
	rays  = rays;
	hits  = hits;

	[Pipeline:gbuffer/pipeline]
		descriptorsets = $scene_geometry/common_state
		                 gbuffer/desc;

	[DescriptorSet:gbuffer/desc]
		storagebuffers = gbuffer/viewports:allgraphics
		                 scene_geometry/transformations:allgraphics;

	[Image:hits/normal]   format = rgba32;
	[Image:hits/position] format = rgba32;

[Include:cdf_images] path = modules/cdf_images.rg;
	[Image:cdf_images/pdf]
		size = 1024 1024;

[Include:compute_pdf] path = modules/compute.rg;
	shaderpath = shaders/pdf_from_visible_geometry.comp.spv;
	dependency = gbuffer/gbuffer;

	[DescriptorSet:compute_pdf/desc]
		storageimages = hits/normal:compute
		                cdf_images/pdf:compute;

[Include:cdf_computation] path = modules/compute_cdf.rg;
	dependency    = compute_pdf/rp;
	pdf_image     = cdf_images/pdf;
	tmp_cdf_image = cdf_images/cdf_tmp;
	cdf_image     = cdf_images/cdf;

[Image:debug] format = rgba32;
	size = 4096 4096;

[DescriptorSet:output_debug]
	textures = debug:allgraphics;

[Include:speckle] path = modules/compute.rg;
	shaderpath = shaders/hologram_speckle_accumulation2.comp.spv;
	dependency = cdf_computation/cdf_v/rp;

	[Pipeline:speckle/pipe]
		descriptorsets = speckle/desc hits/desc_read_only cdf_images/cdf_images;

	[DescriptorSet:speckle/desc]
		ubos           = $scene_geometry/vp:compute #0
		                 $scene_geometry/common_state:compute
		                 $spectral_settings/waveoptic_settings:compute;
		storagebuffers = $lights:compute
		                 $spectral_settings/spectral_lights:compute
		                 $spectral_settings/aperture_settings:compute #5
		                 gbuffer/viewports:compute;
		storageimages  = $speckle_accumulation:compute
		                 debug:compute;