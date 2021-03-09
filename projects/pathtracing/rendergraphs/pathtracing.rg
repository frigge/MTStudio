[Module:scene_geometry] path = modules/geometry.rg;

[Module:rt_hits] path = modules/rt_hits.rg;
[Module:rt_rays] path = modules/rt_rays.rg;
[Module:sd_hits] path = modules/sd_hits.rg;
[Module:sd_rays] path = modules/sd_rays.rg;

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
		storageimages = rt_rays/origin:compute
		                rt_rays/direction:compute;

[Module:raytracing] path = modules/raytracing.rg;
	dependency   = ray_generation/rp;
	scene_module = scene_geometry;
	hits         = rt_hits;
	rays         = rt_rays;


[Module:shadow_rays] path = modules/compute.rg;
	shaderpath = shaders/shadow_rays.comp.spv;
	dependency = raytracing/rp;

	[DescriptorSet:shadow_rays/desc]
		storageimages = rt_hits/normal:compute
		                rt_hits/tangent:compute
		                rt_hits/uv:compute
		                rt_hits/depth:compute
		                rt_rays/origin:compute
		                rt_rays/direction:compute
		                sd_rays/origin:compute
		                sd_rays/direction:compute
		                sd_rays/tmax:compute
		                transmission:compute;
		ubos = settings:compute
		       scene_geometry/vp:compute
		       common_state:compute;
		storagebuffers = lights:compute;

[Module:shadow_trace] path = modules/shadow.rg;
	dependency   = shadow_rays/rp;
	scene_module = scene_geometry;
	hits         = sd_hits;
	rays         = sd_rays;


[Module:lighting] path = modules/compute.rg;
	shaderpath = shaders/lighting.comp.spv;
	dependency = shadow_trace/rp;

	[DescriptorSet:lighting/desc]
	storageimages = transmission:compute
	                sd_hits/miss:compute;


[Module:gbuffer] path = modules/gbuffer.rg;
    asset = scene_geometry/scene;

	[DescriptorSet:gbuffer/desc]
		ubos           = scene_geometry/vp:allgraphics
		                 common_state:allgraphics;
		storagebuffers = scene_geometry/transformations:allgraphics;

	[Shader:gbuffer/frag]
		path = shaders/gbuffer_no_textures.frag.spv;


[Module:accumulation_tonemapping] path = modules/accumulation_tonemapping.rg;
	render_after   = lighting/rp gbuffer/gbuffer;
	input_radiance = transmission;
	output         = imgui/output;
	common_state   = common_state;
	gbuffer        = gbuffer;
	scene_module   = scene_geometry;

[Module:imgui] path = modules/imgui.rg;
	final_pass = accumulation_tonemapping/overlay/rp;