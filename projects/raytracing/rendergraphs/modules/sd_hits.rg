[Image:miss]
	inherit_swapchain_resolution = true;
	format = r32;


[DescriptorSet:sd_hits]
	storageimages = miss:all;


[DescriptorSet:output_sd_miss]
	textures = miss:allgraphics;
