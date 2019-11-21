[Module:scene_geometry] path = ../rendergraphs/modules/geometry.rg;

[Module:gbuffer] path = ../rendergraphs/modules/gbuffer.rg;
	[DescriptorSet:gbuffer/desc]
		ubos = scene_geometry/mvp;

	[Pipeline:gbuffer/pipeline]
		assets = scene_geometry/scene;

[Module:deferred_compute] path = ../rendergraphs/modules/deferred_compute.rg;
	[DescriptorSet:deferred_compute/deferred_compute]
		ubos          = scene_geometry/mvp:compute;
		textures      = gbuffer/normal:compute;
		storageimages = imgui/output:compute;

	[RenderPass:deferred_compute/deferred_compute]
		pretransitions  = imgui/output: shaderreadonlyoptimal -> general;
		posttransitions = imgui/output: general -> shaderreadonlyoptimal;

[Module:imgui] path = ../rendergraphs/modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = deferred_compute/deferred_compute;