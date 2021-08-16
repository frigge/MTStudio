#TODO: this shouldn't be r32. seems really wasteful  to encode binary information  in a r32 image.
# also, "miss" is really not the best name. Maybe "occlusion" or "anyhit" or "visibility" would be better.

[Image:miss]
	inherit_swapchain_resolution = true;
	format = r32;

[DescriptorSet:desc]
	storageimages = miss:all;

[DescriptorSet:output_sd_miss]
	textures = miss:allgraphics;
