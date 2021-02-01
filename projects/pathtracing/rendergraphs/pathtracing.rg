[Module:scene_geometry] path = modules/geometry.rg;

[Module:hits] path = modules/rt_hits.rg;
[Module:rays] path = modules/rt_rays.rg;

[Buffer:lights] hostvisible = true;
[Buffer:settings] hostvisible = true;
[Buffer:common_state] hostvisible = true;

[Image:transmission]
	format                       = rgba32;
	inherit_swapchain_resolution = true;
[Image:accumulation]
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba32;
	transfer_source              = true;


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
		ubos = settings:compute
		       scene_geometry/vp:compute
		       common_state:compute;
		storagebuffers = lights:compute;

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
	                hits/miss:compute;


[Module:accumulation] path = modules/accumulation.rg;
	dependency = lighting/rp;

	[DescriptorSet:accumulation/compute/desc]
		ubos          = scene_geometry/vp:compute
		                common_state:compute;
		storageimages = transmission:compute
		                accumulation:compute;


[Module:tonemapping] path = modules/tonemapping.rg;
	dependency = accumulation/compute/rp;

	[DescriptorSet:tonemapping/compute/desc]
		storageimages = accumulation:compute
		                imgui/output:compute;


[Module:imgui] path = modules/imgui.rg;
	final_pass = tonemapping/compute/rp;