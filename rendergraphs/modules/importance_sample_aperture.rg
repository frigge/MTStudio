[Image:cdf]
	format               = r32;
	size                 = 256 257;
	transfer_source      = true;
	transfer_destination = true;

[Image:tmp_cdf]
	format               = r32;
	size                 = 256 257;
	transfer_destination = true;

[Image:pdf]
	format          = r32;
	size            = 256 256;
	transfer_source = true;

[DescriptorSet:output_pdf]
	textures = pdf:allgraphics;

[DescriptorSet:output_cdf]
	textures = cdf:allgraphics;

[Module:pdf_computation] path = compute.rg;
	[Shader:pdf_computation/shader] path = shaders/sobel.comp.spv;

[Module:cdf_computation] path = compute_cdf.rg;
	[DescriptorSet:cdf_computation/cdf_u/desc]
		storageimages = tmp_cdf:compute
		                cdf:compute;

	[DescriptorSet:cdf_computation/cdf_v/desc]
		storageimages = tmp_cdf:compute
		                cdf:compute;

	[RenderPass:cdf_computation/cdf_u/rp]
		dependencies   = pdf_computation/rp;

