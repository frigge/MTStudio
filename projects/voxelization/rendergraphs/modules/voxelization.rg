[Shader:vert] path = shaders/forward_pos_only.vert.spv;
[Shader:frag] path = shaders/voxelization.frag.spv;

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

[Image:position_pyramid]
	size   = 1024 1024;
	format = rgba32;
	levels = all;

[DescriptorSet:output_position]
	textures = position:allgraphics;

[DescriptorSet:output_position_pyramid]
	textures = position_pyramid:allgraphics;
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
	shaders        = vert:vertex:main
	                 frag:fragment:main;

[RenderPass:raster]
	inherit_swapchain_resolution = false;
	pipelines                    = raster_pipe;
	size                         = 1024;
	clearcolor                   = 0 0 0 0;
	cleardepth                   = 1;
	depthimage                   = depth_image;
	outputs                      = position;

[Include:voxelize] path = modules/compute.rg;
	shaderpath = shaders/voxelization.comp.spv;
	dependency = raster;

	[DescriptorSet:voxelize/desc]
		textures      = position:compute;
		storageimages = position_pyramid<0,10>:compute;

	[Pipeline:voxelize/pipe]
		pushconstants = 4:compute; #invocation, passed by log2_execution