[Buffer:lut_parameters] hostvisible = true;

[Image:lookup_table]
	size   = 1024 1024;
	format = rg32;

[DescriptorSet:output_lookup_table]
	textures = lookup_table:allgraphics;

[Include:lookup_table] path = modules/compute.rg;
	shaderpath = shaders/fresnel_zone_plates.comp.spv;

	[RenderPass:lookup_table/rp]
		size = 1024 1024;

	[Pipeline:lookup_table/pipe]
		descriptorsets = lookup_table/desc
		                 spectral_settings/spectral_settings
						 aperture;

	[DescriptorSet:lookup_table/desc]
		ubos          = lut_parameters:compute;
		storageimages = lookup_table:compute;
