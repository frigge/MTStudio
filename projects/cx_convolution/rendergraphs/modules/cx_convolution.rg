[Include:update] path = compute.rg;
	dependency = $dependency;
	shaderpath = shaders/ias_update.comp.spv;

	[DescriptorSet:update/desc]
		textures      = $cx_filtered:compute;
		storageimages = $cx:compute;

	[RenderPass:update/rp]
		enabled = false;

[Include:cdf_images] path = cdf_images.rg;
	[Image:cdf_images/pdf]
		size = $size $size;

# [Include:wavefront_pdf] path = cx_to_radiance.rg;
# 	dependency = init/rp update/rp;
# 	cx         = $cx;
# 	radiance   = cdf_images/pdf:compute;

[Include:sobel] path = compute.rg;
	# dependency = $dependency update/rp;
	shaderpath  = shaders/sobel.comp.spv;

	[RenderPass:sobel/rp]
		dependencies = $dependency update/rp;

	[DescriptorSet:sobel/desc]
		storageimages = aperture/aperture:compute
		                cx_convolution/cdf_images/pdf:compute;

[Include:cdf_computation] path = compute_cdf.rg;
	# dependency     = wavefront_pdf/compute_module/rp;
	dependency     = sobel/rp;
	pdf_image      = cdf_images/pdf;
	cdf_image      = cdf_images/cdf;
	tmp_cdf_image  = cdf_images/cdf_tmp;

[Buffer:kernel_settings]

[Include:mipmaps] path = modules/mipmaps.rg;
	dependency = $dependency;
	image      = $cx;

[Include:kernel] path = compute.rg;
	shaderpath = shaders/cx_convolution.comp.spv;
	# dependency = cdf_computation/cdf_v/rp;
	# dependency = $dependency;
	dependency = mipmaps/mipmap;

	[DescriptorSet:kernel/desc]
		ubos = $common_state:compute
		       kernel_settings:compute
		       $waveoptic_settings:compute;

		textures       = $cx:compute
		                 cdf_images/cdf:compute
		                 cdf_images/pdf:compute;
		storageimages  = $cx_filtered:compute;

		storagebuffers = $lights:compute
		                 $spectral_lights:compute
		                 $settings:compute;

# [Include:upsample] path = compute.rg;
# 	dependency = kernel/rp;
# 	shaderpath = shaders/upsample.comp.spv;

# 	[DescriptorSet:filter/desc]
# 		textures      = aperture_cx_filtered<1>:compute;
# 		storageimages = aperture_cx_filtered<0>:compute;
