[Include:scene_geometry] path = ../rendergraphs/modules/geometry.rg;

#TODO this rg module is broken
[Include:hits] path = modules/hits.rg;
[Include:gbuffer] path = ../rendergraphs/modules/gbuffer.rg;
	hits = hits;
	[DescriptorSet:gbuffer/desc]
		ubos = scene_geometry/vp:allgraphics;

	[Pipeline:gbuffer/pipeline]
		assets = scene_geometry/scene;

[Include:rt_shadows] path = modules/raytraced_shadows.rg;
	[AccelerationStructure:rt_shadows/accel]
		asset = scene_geometry/scene;

	[DescriptorSet:rt_shadows/raytracing]
		ubos     = imgui/settings:raygen;
		textures = gbuffer/position:raygen
		           gbuffer/normal:raygen;

[Include:deferred_compute] path = modules/compute.rg;
	shaderpath = shaders/deferred_rt_shadows.comp.spv;
	dependency = gbuffer/gbuffer rt_shadows/raytracer;

	[DescriptorSet:deferred_compute/desc]
		ubos          = scene_geometry/vp:compute
		                imgui/settings:compute;
		textures      = gbuffer/normal:compute
		                rt_shadows/light_visibility:compute;
		storageimages = imgui/output:compute;

[Include:imgui] path = ../rendergraphs/modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = deferred_compute/rp;
