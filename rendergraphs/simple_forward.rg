[Module:scene_geometry] path = modules/geometry.rg;

[Shader:vert] path = shaders/diffuse_forward.vert.spv;
[Shader:frag] path = shaders/diffuse_forward.frag.spv;

[DescriptorSet:desc]
	ubos           = scene_geometry/vp;
	storagebuffers = scene_geometry/transformations;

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

[Module:imgui] path = ../rendergraphs/modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = forward;