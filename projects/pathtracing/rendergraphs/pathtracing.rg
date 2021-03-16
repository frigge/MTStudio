[Module:scene_geometry] path = modules/geometry.rg;

[Module:rt_hits] path = modules/rt_hits.rg;
[Module:rt_rays] path = modules/rt_rays.rg;
[Module:sd_hits] path = modules/sd_hits.rg;
[Module:sd_rays] path = modules/sd_rays.rg;

[Buffer:lights] hostvisible = true;
[Buffer:settings] hostvisible = true;
[Buffer:common_state] hostvisible = true;

[Image:throughput]
	format                       = rgba32;
	inherit_swapchain_resolution = true;
[Image:accumulation]
	format                       = rgba32;
	inherit_swapchain_resolution = true;
[Image:lighting_color]
	format                       = rgba32;
	inherit_swapchain_resolution = true;


[Module:init] path = modules/compute.rg;
	shaderpath = shaders/init_pathtracing.comp.spv;

	[DescriptorSet:init/desc]
		storageimages = throughput:compute
		                accumulation:compute;


[Module:ray_generation] path = modules/compute.rg;
	shaderpath = shaders/primary_rays.comp.spv;
	dependency = init/rp;

	[DescriptorSet:ray_generation/desc]
		ubos          = scene_geometry/vp:compute;
		storageimages = rt_rays/origin:compute
		                rt_rays/direction:compute;

[Module:raytracing_first] path = modules/raytracing.rg;
	dependency   = ray_generation/rp;
	scene_module = scene_geometry;
	hits         = rt_hits;
	rays         = rt_rays;


# repeat from here
[Module:shadow_rays_1] path = modules/compute.rg;
	shaderpath = shaders/shadow_rays.comp.spv;
	dependency = raytracing_first/rp;

	[DescriptorSet:shadow_rays_1/desc]
		storageimages = rt_hits/normal:compute
		                rt_hits/tangent:compute
		                rt_hits/uv:compute
		                rt_hits/depth:compute
		                rt_rays/origin:compute
		                rt_rays/direction:compute
		                sd_rays/origin:compute
		                sd_rays/direction:compute
		                sd_rays/tmax:compute
		                lighting_color:compute;
		ubos = settings:compute
		       scene_geometry/vp:compute
		       common_state:compute;
		storagebuffers = lights:compute;

[Module:shadow_trace_1] path = modules/shadow.rg;
	dependency   = shadow_rays_1/rp;
	scene_module = scene_geometry;
	hits         = sd_hits;
	rays         = sd_rays;

[Module:lighting_1] path = modules/compute.rg;
	shaderpath = shaders/lighting.comp.spv;
	dependency = shadow_trace_1/rp;

	[DescriptorSet:lighting_1/desc]
	storageimages = lighting_color:compute
	                accumulation:compute
	                sd_hits/miss:compute;


[Module:extension_rays_1] path = modules/compute.rg;
	shaderpath = shaders/extension_rays.comp.spv;
	dependency = lighting_1/rp;

	[DescriptorSet:extension_rays_1/desc]
		storageimages = rt_hits/normal:compute
		                rt_hits/tangent:compute
		                rt_hits/uv:compute
		                rt_hits/depth:compute
		                rt_rays/origin:compute
		                rt_rays/direction:compute
		                throughput:compute;
		ubos = settings:compute
		       scene_geometry/vp:compute
		       common_state:compute;

[Module:raytracing_1] path = modules/raytracing.rg;
	dependency   = extension_rays_1/rp;
	scene_module = scene_geometry;
	hits         = rt_hits;
	rays         = rt_rays;
# to here


[Module:shadow_rays_final] path = modules/compute.rg;
	shaderpath = shaders/shadow_rays.comp.spv;
	dependency = raytracing_1/rp;

	[DescriptorSet:shadow_rays_final/desc]
		storageimages = rt_hits/normal:compute
		                rt_hits/tangent:compute
		                rt_hits/uv:compute
		                rt_hits/depth:compute
		                rt_rays/origin:compute
		                rt_rays/direction:compute
		                sd_rays/origin:compute
		                sd_rays/direction:compute
		                sd_rays/tmax:compute
		                lighting_color:compute;
		ubos = settings:compute
		       scene_geometry/vp:compute
		       common_state:compute;
		storagebuffers = lights:compute;

[Module:shadow_trace_final] path = modules/shadow.rg;
	dependency   = shadow_rays_final/rp;
	scene_module = scene_geometry;
	hits         = sd_hits;
	rays         = sd_rays;

[Module:lighting_final] path = modules/compute.rg;
	shaderpath = shaders/lighting.comp.spv;
	dependency = shadow_trace_final/rp;

	[DescriptorSet:lighting_final/desc]
	storageimages = lighting_color:compute
	                accumulation:compute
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
	render_after   = lighting_final/rp gbuffer/gbuffer;
	input_radiance = accumulation;
	output         = imgui/output;
	common_state   = common_state;
	gbuffer        = gbuffer;
	scene_module   = scene_geometry;

[Module:imgui] path = modules/imgui.rg;
	final_pass = accumulation_tonemapping/overlay/rp;