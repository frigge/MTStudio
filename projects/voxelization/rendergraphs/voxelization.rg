[Include:scene_geometry] path = modules/geometry.rg;

[Shader:vert] path = shaders/voxelization.vert.spv;
[Shader:frag] path = shaders/voxelization.frag.spv;

[Buffer:lights] hostvisible = true;
[Buffer:common_state] hostvisible = true;

[DescriptorSet:desc]
	ubos           = scene_geometry/vp:allgraphics
	                 common_state:allgraphics;
	storagebuffers = scene_geometry/transformations:allgraphics
	                 lights:allgraphics;

[Pipeline:pipeline]
	assets         = scene_geometry/scene;
	descriptorsets = desc;
	shaders        = vert:vertex:main
	                 frag:fragment:main;

[RenderPass:forward]
	pipelines  = pipeline;
	depth      = true;
	clearcolor = 0 0 0 0;
	cleardepth = 1;
	outputs    = imgui/output;

######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	final_pass = forward;
