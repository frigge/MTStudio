[Include:scene_geometry] path = modules/geometry.rg;

[Shader:vert] path = shaders/forward.vert.spv;
[Shader:frag] path = shaders/forward.frag.spv;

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

[Image:depth] format = d32;
[RenderPass:forward]
	pipelines  = pipeline;
	depthimage = depth;
	clearcolor = 0 0 0 0;
	cleardepth = 1;
	outputs    = imgui/output;

[Include:imgui] path = ../rendergraphs/modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = forward;