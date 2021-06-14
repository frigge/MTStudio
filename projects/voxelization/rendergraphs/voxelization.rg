[Include:scene_geometry] path = modules/geometry.rg;

[Shader:frag] path = shaders/voxelization.frag.spv;

[Buffer:lights] hostvisible = true;
[Buffer:voxel_cam]
	hostvisible = true;

[Image:depth_image]
	size   = 1024 1024;
	format = d32;

[DescriptorSet:output_position]
	textures = position:allgraphics;

[DescriptorSet:output_position_pyramid]
	textures = position_pyramid:allgraphics;
	sampler = nearest;

#need a separate desc set because of the orthographic cam which must not be overridden
#TODO improve this, maybe by reusing Marc's orthographic camera idea ?
[DescriptorSet:voxel_common_state]
		ubos           = voxel_cam:all
		                 scene_geometry/common_state:all;
		storagebuffers = scene_geometry/transformations:all;

[Pipeline:voxel_raster_pipe]
	assets         = scene_geometry/scene;
	descriptorsets = voxel_common_state;
	shaders        = forward/vert:vertex:main
	                 frag:fragment:main;

[Image:position]
	size   = 1024 1024;
	format = rgba32;

[Image:position_pyramid]
	size   = 1024 1024;
	format = rgba32;
	levels = all;

[RenderPass:voxel_raster]
	inherit_swapchain_resolution = false;
	pipelines                    = voxel_raster_pipe;
	size                         = 1024;
	clearcolor                   = 0 0 0 0;
	cleardepth                   = 1;
	depthimage                   = depth_image;
	outputs                      = position;

[Include:voxelize] path = modules/compute.rg;
	shaderpath = shaders/voxelization.comp.spv;
	dependency = voxel_raster;

	[DescriptorSet:voxelize/desc]
		textures      = position:compute;
		storageimages = position_pyramid<0,10>:compute;

	[Pipeline:voxelize/pipe]
		pushconstants = 4:compute; #invocation, passed by log2_execution

[Buffer:lights] hostvisible = true;

# voxel fronts >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
#single quad
[Buffer:voxel_pos]
	size        = 4;
	hostvisible = true;

[Buffer:voxel_front_indices]
	size        = 6;
	hostvisible = true;

[VertexAttribute:voxel_pos]
	buffer = voxel_pos;
	format = rgb32;

[Asset:voxel_pos]
	index_buffer = voxel_front_indices;
	attributes   = voxel_pos;

[Shader:constant_frag] path = shaders/constant.frag.spv;
[Shader:voxel_pos_vert] path = shaders/voxelization.vert.spv;
[DescriptorSet:voxel_desc]
	ubos     = scene_geometry/vp:allgraphics;
	textures = position_pyramid:allgraphics;
	
[Pipeline:voxel_fronts]
	type           = graphics;
	assets         = voxel_pos;
	descriptorsets = voxel_desc;
	shaders        = voxel_pos_vert:vertex:main
	                 constant_frag:fragment:main;
# <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< voxel fronts

[Include:forward] path = modules/forward_rendering.rg;
	dependency     = voxelize/rp;
	scene_geometry = scene_geometry;
	common_state   = scene_geometry/common_state;
	outputs        = imgui/output;
	lights         = lights;

	[RenderPass:forward/rp]
		pipelines = forward/pipeline voxel_fronts;
		# pipelines = voxel_fronts;

######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	# final_pass = voxelize/rp;
	final_pass = forward/rp;