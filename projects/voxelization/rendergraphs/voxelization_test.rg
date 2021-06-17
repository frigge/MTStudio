[Include:scene_geometry] path = modules/geometry.rg;

[Include:voxelize] path = modules/voxelization.rg;
	scene_geometry = scene_geometry;

# voxel fronts >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>
# [Shader:constant_frag] path = shaders/constant.frag.spv;
# [Shader:voxel_pos_vert] path = shaders/voxelization.vert.spv;

# #single quad
# [Buffer:voxel_pos]
# 	size        = 4;
# 	hostvisible = true;

# [Buffer:voxel_front_indices]
# 	size        = 6;
# 	hostvisible = true;

# [VertexAttribute:voxel_pos]
# 	buffer = voxel_pos;
# 	format = rgb32;

# [Asset:voxel_pos]
# 	index_buffer = voxel_front_indices;
# 	attributes   = voxel_pos;

# [DescriptorSet:voxel_desc]
# 	ubos     = scene_geometry/vp:allgraphics;
# 	textures = voxelize/position_pyramid:allgraphics;
	
# [Pipeline:voxel_fronts]
# 	type           = graphics;
# 	assets         = voxel_pos;
# 	descriptorsets = voxel_desc;
# 	shaders        = voxel_pos_vert:vertex:main
# 	                 constant_frag:fragment:main;
# <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< voxel fronts

[Buffer:lights] hostvisible = true;
[Include:forward] path = modules/forward_rendering.rg;
	# dependency     = voxelize/rp;
	scene_geometry = scene_geometry;
	asset          = scene_geometry/scene_pos_only;
	common_state   = scene_geometry/common_state;
	outputs        = imgui/output;
	lights         = lights;

# 	[RenderPass:forward/rp]
# 		pipelines = forward/pipeline;
# 	# 	# pipelines = forward/pipeline voxel_fronts;
# 	# 	# pipelines = voxel_fronts;

######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	final_pass = voxelize/voxelize/rp;
	# final_pass = forward/rp;