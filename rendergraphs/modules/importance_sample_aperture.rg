[Module:cdf_images] path = modules/cdf_images.rg;

[DescriptorSet:output_pdf]
	textures = cdf_images/pdf:allgraphics;

[DescriptorSet:output_cdf]
	textures = cdf_images/cdf:allgraphics;

[Module:pdf_computation] path = compute.rg;
	[Shader:pdf_computation/shader] path = shaders/sobel.comp.spv;

[Module:cdf_computation] path = compute_cdf.rg;
	[DescriptorSet:cdf_computation/cdf_u/desc]
		storageimages = cdf_images/cdf_tmp:compute
		                cdf_images/cdf:compute;

	[DescriptorSet:cdf_computation/cdf_v/desc]
		storageimages = cdf_images/cdf_tmp:compute
		                cdf_images/cdf:compute;

	[RenderPass:cdf_computation/cdf_u/rp]
		dependencies   = pdf_computation/rp;

