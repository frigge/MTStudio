[Module:scene_geometry] path = modules/geometry.rg;

[Module:gbuffer] path = modules/gbuffer.rg;
	[DescriptorSet:gbuffer/desc]
		ubos = scene_geometry/mvp;

	[Pipeline:gbuffer/pipeline]
		assets = scene_geometry/scene;

[Module:deferred_compute] path = modules/compute.rg;
	[Shader:deferred_compute/shader]
		path = shaders/basic_deferred.comp.spv;
	
	[DescriptorSet:deferred_compute/desc]
		ubos          = scene_geometry/mvp:compute;
		textures      = gbuffer/normal:compute;
		storageimages = imgui/output:compute;

	[RenderPass:deferred_compute/rp]
		dependencies = gbuffer/gbuffer;
		pretransitions  = imgui/output: shaderreadonlyoptimal -> general;
		posttransitions = imgui/output: general -> shaderreadonlyoptimal;

[Module:imgui] path = ../rendergraphs/modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = deferred_compute/rp;