[Include:scene_geometry] path = modules/geometry.rg;

[Include:hits] path = modules/hits.rg;
[Include:gbuffer] path = modules/gbuffer.rg;
	[Pipeline:gbuffer/pipeline]
	    descriptorsets = scene_geometry/common_state gbuffer/desc;
	[DescriptorSet:gbuffer/desc]
		storagebuffers = scene_geometry/transformations:allgraphics;

	[Pipeline:gbuffer/pipeline]
		assets = scene_geometry/scene;
		
	[Shader:gbuffer/frag] path = shaders/gbuffer_debug_normal.frag.spv;
		
	[RenderPass:gbuffer/gbuffer]
		outputs = hits/normal swapchain;

#[Include:imgui] path = ../rendergraphs/modules/imgui.rg;
#	[RenderPass:imgui/imgui]
#		dependencies = gbuffer/gbuffer;
#		# dependencies = deferred_compute/rp;