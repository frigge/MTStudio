[Shader:geom] path = shaders/multi_viewport_gbuffer.geom.spv;

[Include:gbuffer] path = modules/gbuffer.rg;
	asset = scene_geometry/scene;
	hits  = hits;

	# [Shader:gbuffer/vert] path = shaders/multi_viewport_gbuffer.vert.spv;

	[Pipeline:gbuffer/pipeline]
		descriptorsets = scene_geometry/common_state
		                 gbuffer/desc
		                 pbr_materials/materials;
		shaders =        gbuffer/vert:vertex:main
		                 geom:geometry:main
		                 gbuffer/frag:fragment:main;
		pushconstants =  4:allgraphics;

	[DescriptorSet:gbuffer/desc]
		storagebuffers = scene_geometry/transformations:allgraphics
		                 gbuffer/viewports:allgraphics;
						 

	[RenderPass:gbuffer/gbuffer]
		dependencies = gbuffer/viewport_generation/rp;
