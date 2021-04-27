[Module:scene_geometry] path = modules/geometry.rg;
[Module:pbr_materials] path = modules/materials.rg;

[Module:rt_hits] path = modules/rt_hits.rg;
[Module:rt_rays] path = modules/rt_rays.rg;
[Module:sd_hits] path = modules/sd_hits.rg;
[Module:sd_rays] path = modules/sd_rays.rg;

[Buffer:instancedata]
	transfer_destination = true;

[AccelerationStructure:accel]
	asset           = scene_geometry/scene;
	instancedata    = instancedata;
	transformations = scene_geometry/transformations;

[Buffer:settings] hostvisible = true;
[Buffer:lights] hostvisible = true;

[Image:throughput]
	format                       = rgba32;
	inherit_swapchain_resolution = true;
[Image:throughput_light]
	format                       = rgba32;
	inherit_swapchain_resolution = true;
[Image:accumulation]
	format                       = rgba32;
	inherit_swapchain_resolution = true;


[Module:init] path = modules/compute.rg;
	shaderpath = shaders/pathtracing_init.comp.spv;

	[DescriptorSet:init/desc]
		storagebuffers = settings:compute;
		storageimages = throughput:compute
		                accumulation:compute;


[Module:ray_generation] path = modules/compute.rg;
	shaderpath = shaders/primary_rays.comp.spv;
	dependency = init/rp;

	[DescriptorSet:ray_generation/desc]
		ubos = scene_geometry/vp:compute;

	[Pipeline:ray_generation/pipe]
		descriptorsets = ray_generation/desc
		                 rt_rays/desc;

[Module:raytracing] path = modules/raytracing.rg;
	dependency   = ray_generation/rp;
	scene_module = scene_geometry;
	accel        = accel;
	hits         = rt_hits;
	rays         = rt_rays;


[Module:extension1] path = modules/pathtracing_extension.rg;
	dependency       = raytracing/rp;
	scene_geometry   = scene_geometry;
	materials        = pbr_materials;
	settings         = settings;
	lights           = lights;
	accel            = accel;
	throughput       = throughput;
	throughput_light = throughput_light;
	accumulation     = accumulation;
	rt_hits          = rt_hits;
	rt_rays          = rt_rays;
	sd_hits          = sd_hits;
	sd_rays          = sd_rays;

[Module:extension2] path = modules/pathtracing_extension.rg;
	dependency       = extension1/raytracing/rp;
	scene_geometry   = scene_geometry;
	materials        = pbr_materials;
	settings         = settings;
	lights           = lights;
	accel            = accel;
	throughput       = throughput;
	throughput_light = throughput_light;
	accumulation     = accumulation;
	rt_hits          = rt_hits;
	rt_rays          = rt_rays;
	sd_hits          = sd_hits;
	sd_rays          = sd_rays;


#[Module:shadow_rays] path = modules/compute.rg;
#	shaderpath = shaders/shadow_rays.comp.spv;
##	dependency = raytracing/rp;
#	dependency = extension1/raytracing/rp;
##	dependency = extension2/raytracing/rp;
#
#	[DescriptorSet:shadow_rays/desc]
#		storageimages = throughput_light:compute;
#		storagebuffers = lights:compute;
#
#	[Pipeline:shadow_rays/pipe]
#		descriptorsets = shadow_rays/desc
#		                 rt_hits/desc
#		                 rt_rays/desc
#		                 sd_rays/desc
#		                 scene_geometry/common_state
#		                 pbr_materials/materials;
#
#[Module:shadow] path = modules/shadow.rg;
#	dependency   = shadow_rays/rp;
#	scene_module = scene_geometry;
#	accel        = accel;
#	hits         = sd_hits;
#	rays         = sd_rays;
#
#[Module:light] path = modules/compute.rg;
#	shaderpath = shaders/pathtracing_light.comp.spv;
#	dependency = shadow/rp;
#
#	[DescriptorSet:light/desc]
#	storageimages = throughput:compute
#	                accumulation:compute
#	                throughput_light:compute;
#
#	[Pipeline:light/pipe]
#		descriptorsets = light/desc
#		                 sd_hits/desc;


#[Module:accumulation_tonemapping] path = modules/accumulation_tonemapping.rg;
#	render_after   = light/rp;
#	input_radiance = accumulation;
#	output         = imgui/output;
#	common_state   = scene_geometry/common_state;
#	gbuffer        = rt_hits;
#	scene_module   = scene_geometry;

[Image:accumulator]
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba32;
	transfer_source              = true;

[Module:accumulation] path = modules/accumulation.rg;
#	dependency = light/rp;
#	dependency = extension1/light/rp;
	dependency = extension2/light/rp;

	[DescriptorSet:accumulation/compute/desc]
		ubos          = scene_geometry/common_state:compute;
		storageimages = accumulation:compute
		                accumulator:compute;

[Module:tonemapping] path = modules/tonemapping.rg;
	dependency = accumulation/compute/rp;

	[DescriptorSet:tonemapping/compute/desc]
		textures = accumulator:compute;
		storageimages = imgui/output:compute;

[Module:imgui] path = modules/imgui.rg;
#	final_pass = accumulation_tonemapping/overlay/rp;
	final_pass = tonemapping/compute/rp;