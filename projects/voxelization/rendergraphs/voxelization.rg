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

[Image:min_depth_pyramid]
	size   = 1024 1024;
	format = r32;
	levels = full;

[DescriptorSet:output_depth]
	textures = depth_image:allgraphics;

[DescriptorSet:output_min_depth_pyramid]
	textures = min_depth_pyramid:allgraphics;

[Pipeline:voxel_raster_pipe]
	pushconstants  = 4:vertex; #drawId
	assets         = scene_geometry/scene;
	descriptorsets = desc;
	shaders        = vert:vertex:main
	                 frag:fragment:main;

[RenderPass:voxel_raster]
	inherit_swapchain_resolution = false;
	pipelines                    = voxel_raster_pipe;
	size                         = 1024;
	depth                        = true;
	clearcolor                   = 0 0 0 0;
	cleardepth                   = 1;
	depthimage                   = depth_image;
	outputs                      = imgui/output;

[Include:voxelize] path = modules/compute.rg;
	shaderpath = shaders/voxelization.comp.spv;
	dependency = voxel_raster;

	[DescriptorSet:voxelize/desc]
		textures      = depth_image:compute;
		storageimages = min_depth_pyramid<0,10>:compute;

	[Pipeline:voxelize/pipe]
		pushconstants = 4:compute; #invocation, passed by log2_execution

######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	final_pass = voxelize/rp;
	# final_pass = voxel_raster;
