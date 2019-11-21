[Module:scene_geometry] path = ../rendergraphs/modules/geometry.rg;

[Module:rt_gbuffer] path = ../rendergraphs/modules/raytraced_gbuffer.rg;
	[DescriptorSet:rt_gbuffer/descset]
		ubos           = scene_geometry/mvp:raygen;
		storagebuffers = scene_geometry/position:closesthit
		                 scene_geometry/normal:closesthit
		                 scene_geometry/indices:closesthit;

	[AccelerationStructure:rt_gbuffer/accel]
		asset = scene_geometry/scene;

	[Pipeline:rt_gbuffer/rt_gbuffer]
		assets = scene_geometry/scene;

[Module:deferred_compute] path = ../rendergraphs/modules/deferred_compute.rg;
	[DescriptorSet:deferred_compute/deferred_compute]
		ubos          = scene_geometry/mvp:compute;
		textures      = rt_gbuffer/normal:compute;
		storageimages = imgui/output:compute;

	[RenderPass:deferred_compute/deferred_compute]
		dependencies    = rt_gbuffer/rt_gbuffer;
		pretransitions  = imgui/output: shaderreadonlyoptimal -> general;
		posttransitions = imgui/output: general -> shaderreadonlyoptimal;

[Module:imgui] path = ../rendergraphs/modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = deferred_compute/deferred_compute;












#settings ...
[Buffer:settings]
	size = 4;

[DescriptorSet:settings] ubos = settings:allgraphics;
