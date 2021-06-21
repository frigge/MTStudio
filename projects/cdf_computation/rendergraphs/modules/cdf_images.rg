[Image:pdf]
	format          = r32;
	transfer_source = true;

[Image:cdf]
	format               = r32;
	transfer_source      = true;
	transfer_destination = true;

[Image:cdf_tmp]
	format               = r32;
	transfer_destination = true;

[DescriptorSet:cdf_images]
	textures = pdf:compute cdf:compute;

[DescriptorSet:output_pdf]
	textures = pdf:allgraphics;

[DescriptorSet:output_cdf]
	textures = cdf:allgraphics;
