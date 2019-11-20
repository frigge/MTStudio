[Module:scene_geoemetry]
	path = ../rendergraphs/geometry_module.rg;

[Module:rt_gbuffer]
	path = ../rendergraphs/rt_gbuffer_module.rg;
	[DescriptorSet:rt_gbuffer]
		ubos           = mvp:raygen;
		storagebuffers = position:closesthit normal:closesthit indices:closesthit;

	[AccelerationStructure:rt_gbuffer]
		asset = scene;

[Module:deferred_compute]
	path = ../rendergraphs/basic_deferred_compute_module.rg;
	[DescriptorSet:deferred_compute]
		ubos          = mvp:compute;
		textures      = rt_gbuffer_normal:compute;
		storageimages = output:compute;

	[RenderPass:deferred_compute]
		dependencies = rt_gbuffer;

[Module:imgui]
	path = ../rendergraphs/imgui_module.rg;
	[RenderPass:imgui]
		dependencies = deferred_compute;












#settings ...
[Buffer:settings]
	size = 4;

[DescriptorSet:settings] ubos = settings:allgraphics;
