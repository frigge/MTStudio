[Module:scene_geometry] path = modules/geometry.rg;

[Module:rt_hits] path = modules/rt_hits.rg;
[Module:rt_rays] path = modules/rt_rays.rg;
[Module:sd_hits] path = modules/sd_hits.rg;
[Module:sd_rays] path = modules/sd_rays.rg;

[Buffer:lights] hostvisible = true;
[Buffer:settings] hostvisible = true;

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
		storageimages = lighting_color:compute;
		ubos = settings:compute;
		storagebuffers = lights:compute;

	[Pipeline:shadow_rays_1/pipe]
		descriptorsets = shadow_rays_1/desc
		                 rt_hits/rt_hits
		                 rt_rays/rt_rays
		                 sd_rays/sd_rays
		                 scene_geometry/common_state;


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
	                accumulation:compute;

	[Pipeline:lighting_1/pipe]
		descriptorsets = lighting_1/desc
		                 sd_hits/sd_hits;


[Module:extension_rays_1] path = modules/compute.rg;
	shaderpath = shaders/extension_rays.comp.spv;
	dependency = lighting_1/rp;

	[DescriptorSet:extension_rays_1/desc]
		storageimages = throughput:compute;
		ubos = settings:compute;

	[Pipeline:extension_rays_1/pipe]
		descriptorsets = extension_rays_1/desc
		                 rt_hits/rt_hits
		                 rt_rays/rt_rays
		                 scene_geometry/common_state;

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
		storageimages = lighting_color:compute;
		ubos = settings:compute;
		storagebuffers = lights:compute;

	[Pipeline:shadow_rays_final/pipe]
		descriptorsets = shadow_rays_final/desc
		                 rt_hits/rt_hits
		                 rt_rays/rt_rays
		                 sd_rays/sd_rays
		                 scene_geometry/common_state;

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
	                accumulation:compute;

	[Pipeline:lighting_final/pipe]
		descriptorsets = lighting_final/desc
		                 sd_hits/sd_hits;


#[Module:pbr_materials] path = modules/materials.rg;
#[Module:gbuffer] path = modules/gbuffer.rg;
#	asset = scene_geometry/scene;
#
#	[Shader:gbuffer/vert] path = shaders/gbuffer_jittered.vert.spv;
#
#	[Pipeline:gbuffer/pipeline]
#	    descriptorsets = scene_geometry/common_state
#		                 pbr_materials/materials
#						 gbuffer/desc;
#
#	[DescriptorSet:gbuffer/desc]
#		storagebuffers = scene_geometry/transformations:allgraphics;
#
#[Module:accumulation_tonemapping] path = modules/accumulation_tonemapping.rg;
#	render_after   = lighting_final/rp gbuffer/gbuffer;
#	input_radiance = accumulation;
#	output         = imgui/output;
#	common_state   = scene_geometry/common_state;
#	gbuffer        = gbuffer;
#	scene_module   = scene_geometry;

[Image:accumulator]
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba32;
	transfer_source              = true;

[Module:accumulation] path = modules/xma.rg;
	dependency = lighting_final/rp;

	[DescriptorSet:accumulation/compute/desc]
		ubos          = scene_geometry/common_state:compute;
		storageimages = accumulation:compute accumulator:compute;

[Module:tonemapping] path = modules/tonemapping.rg;
	dependency = accumulation/compute/rp;

	[DescriptorSet:tonemapping/compute/desc]
		textures = accumulator:compute;
		storageimages = imgui/output:compute;

[Module:imgui] path = modules/imgui.rg;
#	final_pass = accumulation_tonemapping/overlay/rp;
	final_pass = tonemapping/compute/rp;