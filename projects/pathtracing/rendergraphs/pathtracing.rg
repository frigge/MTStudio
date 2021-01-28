[Module:scene_geometry] path = modules/geometry.rg;

[Module:hits] path = modules/rt_hits.rg;
[Module:rays] path = modules/rt_rays.rg;

[Buffer:settings]

[Image:transmission]
	format                       = rgba8;
	inherit_swapchain_resolution = true;


[Module:ray_generation] path = modules/compute.rg;
	shaderpath = shaders/primary_rays.comp.spv;

	[DescriptorSet:ray_generation/desc]
		ubos          = scene_geometry/vp:compute;
		storageimages = rays/origin:compute
		                rays/direction:compute;

[Module:raytracing] path = modules/raytracing.rg;
	dependency   = ray_generation/rp;
	scene_module = scene_geometry;
	hits         = hits;
	rays         = rays;


[Module:shadow_rays] path = modules/compute.rg;
	shaderpath = shaders/shadow_rays.comp.spv;
	dependency = raytracing/rp;

	[DescriptorSet:shadow_rays/desc]
		storageimages          = hits/normal:compute
		                         hits/tangent:compute
		                         hits/uv:compute
		                         hits/depth:compute
		                         rays/origin:compute
		                         rays/direction:compute
		                         rays/tmax:compute
		                         transmission:compute;
		ubos = settings:compute;

[Module:shadow_trace] path = modules/shadow.rg;
	dependency   = shadow_rays/rp;
	scene_module = scene_geometry;
	hits         = hits;
	rays         = rays;


[Module:lighting] path = modules/compute.rg;
	shaderpath = shaders/lighting.comp.spv;
	dependency = shadow_trace/rp;

	[DescriptorSet:lighting/desc]
	storageimages = transmission:compute
	                hits/miss:compute
	                imgui/output:compute;


[Module:imgui] path = ../rendergraphs/modules/imgui.rg;
	final_pass = lighting/rp;