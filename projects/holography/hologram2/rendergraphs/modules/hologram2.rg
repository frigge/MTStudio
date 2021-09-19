[Include:cdf_images] path = modules/cdf_images.rg;
	[Image:cdf_images/pdf]
		size = $size $size;

[Include:compute_pdf] path = modules/compute.rg;
	shaderpath = shaders/pdf_from_visible_geometry.comp.spv;
	dependency = $dependency;

	[RenderPass:compute_pdf/rp]
		inherit_swapchain_resolution = false;
		size                         = $size $size;

	[DescriptorSet:compute_pdf/desc]
		storageimages = $hits/normal:compute
		                cdf_images/pdf:compute;

[Include:cdf_computation] path = modules/compute_cdf.rg;
	dependency    = compute_pdf/rp;
	pdf_image     = cdf_images/pdf;
	tmp_cdf_image = cdf_images/cdf_tmp;
	cdf_image     = cdf_images/cdf;

[Image:debug] format = rgba32;
	size = $size $size;

[DescriptorSet:output_debug]
	textures = debug:allgraphics;

[Include:speckle] path = modules/compute.rg;
	shaderpath = shaders/hologram_speckle_accumulation2.comp.spv;
	dependency = cdf_computation/cdf_v/rp;

	[RenderPass:speckle/rp]
		inherit_swapchain_resolution = false;
		size                         = $size $size;

	[Pipeline:speckle/pipe]
		descriptorsets = $scene_geometry/common_state
		                 speckle/desc
						 spectral_settings/spectral_settings
						 aperture
		                 $hits/desc_read_only
						 cdf_images/cdf_images;

	[DescriptorSet:speckle/desc]
		ubos           = lut_parameters:compute;
		storagebuffers = $lights:compute
		                 $viewports:compute;
		storageimages  = $speckle_accumulation:compute
		                 debug:compute;
		sampler        = nearest;
		textures       = lookup_table:compute;