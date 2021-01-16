[Module:scene_geometry] path = modules/geometry.rg;

[Module:rays] path = modules/rt_rays.rg;
[Module:hits] path = modules/rt_hits.rg;

[Module:ray_generation] path = modules/compute.rg;
	shaderpath = shaders/primary_rays.comp.spv;

	[DescriptorSet:ray_generation/desc]
		ubos          = scene_geometry/vp:compute;
		storageimages = rays/origin:compute
		                rays/direction:compute;

[Module:raytracing] path = raytracing.rg;
	dependency   = ray_generation/rp;
	scene_module = scene_geometry;
	hits         = hits;
	rays         = rays;

[Module:imgui] path = modules/imgui.rg;
	final_pass = raytracing/rp;