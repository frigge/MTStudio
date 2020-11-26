[Module:cdf_images] path = cdf_images.rg;

[DescriptorSet:output_pdf]
	textures = cdf_images/pdf:allgraphics;

[DescriptorSet:output_cdf]
	textures = cdf_images/cdf:allgraphics;

[Module:pdf_computation] path = compute.rg;
	shaderpath  = shaders/sobel.comp.spv;
	depdendency = $dependency;

	[DescriptorSet:pdf_computation/desc]
		storageimages = $aperture:compute $aperture_pdf:compute;

[Module:cdf_computation] path = compute_cdf.rg;
	pdf_image     = cdf_images/pdf;
	cdf_image     = cdf_images/cdf;
	tmp_cdf_image = cdf_images/cdf_tmp;

	[RenderPass:cdf_computation/cdf_u/rp]
		dependencies = pdf_computation/rp;

