[Module:scene_geometry] path = ../rendergraphs/modules/geometry.rg;

[Module:gbuffer] path = ../rendergraphs/modules/gbuffer.rg;
	[DescriptorSet:gbuffer/desc]
		ubos = scene_geometry/mvp:allgraphics;

	[Pipeline:gbuffer/pipeline]
		assets = scene_geometry/scene;

[Module:rt_shadows] path = ../rendergraphs/modules/raytraced_shadows.rg;
	[AccelerationStructure:rt_shadows/accel]
		asset = scene_geometry/scene;

	[DescriptorSet:rt_shadows/raytracing]
		ubos     = imgui/settings:raygen;
		textures = gbuffer/position:raygen
		           gbuffer/normal:raygen;

[Module:deferred_compute] path = ../rendergraphs/modules/deferred_compute.rg;
	[Shader:deferred_compute/deferred_compute]
		path = shaders/deferred_rt_shadows.comp.spv;

	[DescriptorSet:deferred_compute/deferred_compute]
		ubos          = scene_geometry/mvp:compute
		                imgui/settings:compute;
		textures      = gbuffer/normal:compute
		                rt_shadows/light_visibility:compute;
		storageimages = imgui/output:compute;

	[RenderPass:deferred_compute/deferred_compute]
		dependencies    = rt_shadows/raytracer;
		pretransitions  = imgui/output: shaderreadonlyoptimal -> general;
		posttransitions = imgui/output: general -> shaderreadonlyoptimal;

[Module:imgui] path = ../rendergraphs/modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = deferred_compute/deferred_compute;
