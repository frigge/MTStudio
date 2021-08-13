[Shader:vert] path = shaders/forward_pos_only.vert.spv;

[Buffer:cam]
	hostvisible = true;

[Buffer:settings]
	hostvisible = true;
	per_swapchain_image = true;

[Image:depth_image]
	size   = 1024 1024;
	format = d32;

[Image:position]
	size   = 1024 1024;
	format = rgba32;

[Image:depth_pyramid_front]
	size   = 1024 1024;
	format = r32;
	levels = all;

[Image:depth_pyramid_back]
	size   = 1024 1024;
	format = r32;
	levels = all;

[DescriptorSet:output_depth_pyramid_front]
	textures = depth_pyramid_front:allgraphics;
	sampler  = nearest;

[DescriptorSet:output_depth_pyramid_back]
	textures = depth_pyramid_back:allgraphics;
	sampler  = nearest;

#need a separate desc set because of the orthographic cam which must not be overridden
#TODO improve this, maybe by reusing Marc's orthographic camera idea ?
[DescriptorSet:common_state]
		ubos           = cam:all
		                 scene_geometry/common_state:all;
		storagebuffers = scene_geometry/transformations:all;

[Pipeline:raster_pipe]
	assets         = scene_geometry/scene_pos_normal;
	descriptorsets = common_state;
	shaders        = vert:vertex:main;

[RenderPass:raster]
	inherit_swapchain_resolution = false;
	pipelines                    = raster_pipe;
	size                         = 1024;
	clearcolor                   = 0 0 0 0;
	cleardepth                   = 1;
	depthimage                   = depth_image;
	outputs                      = position;

[Include:voxelize_back] path = modules/compute.rg;
	shaderpath = shaders/voxelization_max.comp.spv;
	dependency = raster;

	[DescriptorSet:voxelize_back/desc]
		textures      = depth_image:compute;
		storageimages = depth_pyramid_back<0,10>:compute;

	[Pipeline:voxelize_back/pipe]
		pushconstants = 4:compute; #invocation, passed by log2_execution

[Include:voxelize] path = modules/compute.rg;
	shaderpath = shaders/voxelization_min.comp.spv;
	dependency = voxelize_back/rp;

	[DescriptorSet:voxelize/desc]
		textures      = depth_image:compute;
		storageimages = depth_pyramid_front<0,10>:compute;

	[Pipeline:voxelize/pipe]
		pushconstants = 4:compute; #invocation, passed by log2_execution