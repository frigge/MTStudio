[Image:miss]
	inherit_swapchain_resolution = true;
	format = r32;


[DescriptorSet:desc]
	storageimages = miss:all;


[DescriptorSet:output_sd_miss]
	textures = miss:allgraphics;
