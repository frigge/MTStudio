[Module:scene_geometry] path = modules/geometry.rg;

[Module:gbuffer] path = modules/gbuffer.rg;
	[DescriptorSet:gbuffer/desc]
		ubos           = scene_geometry/vp:allgraphics common_state:allgraphics;
		storagebuffers = scene_geometry/transformations:allgraphics;

	[Pipeline:gbuffer/pipeline]
		assets = scene_geometry/scene;
		
	[Shader:gbuffer/frag] path = shaders/gbuffer_debug_normal.frag.spv;
		
	[RenderPass:gbuffer/gbuffer]
		outputs = gbuffer/normal swapchain;

[Buffer:common_state] hostvisible = true;


#[Module:imgui] path = ../rendergraphs/modules/imgui.rg;
#	[RenderPass:imgui/imgui]
#		dependencies = gbuffer/gbuffer;
#		# dependencies = deferred_compute/rp;