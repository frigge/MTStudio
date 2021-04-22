[Include:mipmaps] path = modules/mipmaps.rg;
	image = $input;

[Include:wavelet] path = modules/compute.rg;
	shaderpath = shaders/wavelet_transform.comp.spv;
	dependency = mipmaps/mipmap;

	[Pipeline:wavelet/pipe]
		pushconstants = 4:compute;

	# [DescriptorSet:wavelet/desc]
	# 	textures      = $input:compute;
	# 	storageimages = $output<0,14>:compute;