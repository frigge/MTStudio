[Module:scene_geoemetry]
	path = ../rendergraphs/geometry_module.rg;

[Module:gbuffer]
	path = ../rendergraphs/basic_gbuffer_module.rg;

	[DescriptorSet:gbuffer]
		ubos = mvp;

	[Pipeline:gbuffer]
		assets = scene;

[Buffer:settings]
	size = 4;

[DescriptorSet:settings] ubos = settings:allgraphics;

[Module:deferred_compute]
	path = ../rendergraphs/basic_deferred_compute_module.rg;
	[DescriptorSet:deferred_compute]
		ubos          = mvp:compute;
		textures      = gbuffer_normal:compute;
		storageimages = output:compute;

[Module:imgui]
	path = ../rendergraphs/imgui_module.rg;

[RenderPass:imgui]
	dependencies = deferred_compute;