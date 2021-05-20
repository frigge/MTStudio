[Include:scene_geometry] path = modules/geometry.rg;
[Include:voxel_fronts] path = modules/geometry.rg;

[Shader:vert] path = shaders/voxelization.vert.spv;
[Shader:frag] path = shaders/voxelization.frag.spv;

[Buffer:lights] hostvisible = true;
[Buffer:voxel_cam]
	hostvisible         = true;
	# per_swapchain_image = false;

[DescriptorSet:desc]
	ubos           = voxel_cam:allgraphics;
	storagebuffers = scene_geometry/transformations:allgraphics;

[Image:depth_image]
	size   = 1024 1024;
	format = d32;

[DescriptorSet:output_position]
	textures = position:allgraphics;

[DescriptorSet:output_position_pyramid]
	textures = position_pyramid:allgraphics;
	sampler = nearest;

[Pipeline:voxel_raster_pipe]
	pushconstants  = 4:vertex; #drawId
	assets         = scene_geometry/scene;
	descriptorsets = desc;
	shaders        = vert:vertex:main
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
	depth                        = true;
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
[Buffer:common_state] hostvisible = true;
[Include:forward] path = modules/forward_rendering.rg;
	scene_geometry = voxel_fronts;
	common_state   = common_state;
	outputs        = imgui/output;
	lights         = lights;

######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	final_pass = voxelize/rp;
	# final_pass = voxel_raster;
