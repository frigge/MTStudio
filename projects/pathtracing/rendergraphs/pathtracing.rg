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
[Buffer:area_lights] hostvisible = true;

[Image:throughput_brdf]
	format                       = rgba32;
	inherit_swapchain_resolution = true;
[Image:throughput_light]
	format                       = rgba32;
	inherit_swapchain_resolution = true;
[Image:probability_brdf]
	format                       = r32;
	inherit_swapchain_resolution = true;
[Image:probability_light]
	format                       = r32;
	inherit_swapchain_resolution = true;
[Image:path_length]
	format                       = r16u;
	inherit_swapchain_resolution = true;
[Image:path_accumulator]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[DescriptorSet:output_throughput_brdf]
	textures = throughput_brdf:allgraphics;
[DescriptorSet:output_throughput_light]
	textures = throughput_light:allgraphics;
[DescriptorSet:output_probability_brdf]
	textures = probability_brdf:allgraphics;
[DescriptorSet:output_probability_light]
	textures = probability_light:allgraphics;
[DescriptorSet:output_path_length]
	textures = path_length:allgraphics;
[DescriptorSet:output_path_accumulator]
	textures = path_accumulator:allgraphics;

[DescriptorSet:pt_common]
	storageimages = throughput_brdf:compute
	                throughput_light:compute
	                probability_brdf:compute
	                probability_light:compute
	                path_length:compute;
	storagebuffers = settings:compute;


[Module:init] path = modules/compute.rg;
	shaderpath = shaders/pt_init.comp.spv;

	[DescriptorSet:init/desc]
		storageimages = path_length:compute
		                throughput_brdf:compute
		                path_accumulator:compute;
		storagebuffers = settings:compute;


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


#[Module:extension1] path = modules/pt_extension.rg;
#	dependency        = raytracing/rp;
#
#[Module:extension2] path = modules/pt_extension.rg;
#	dependency        = extension1/post/rp;
#
#[Module:extension3] path = modules/pt_extension.rg;
#	dependency        = extension2/post/rp;

[Module:extension] path = modules/pt_extension.rg;

#[Module:accumulation_tonemapping] path = modules/accumulation_tonemapping.rg;
#	render_after   = light/rp;
#	input_radiance = path_accumulator;
#	output         = imgui/output;
#	common_state   = scene_geometry/common_state;
#	gbuffer        = rt_hits;
#	scene_module   = scene_geometry;

[Image:total_accumulator]
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba32;
	transfer_source              = true;

[Module:accumulation] path = modules/accumulation.rg;
#	dependency = extension1/post/rp;
#	dependency = extension2/post/rp;
#	dependency = extension3/post/rp;

	[DescriptorSet:accumulation/compute/desc]
		ubos          = scene_geometry/common_state:compute;
		storageimages = path_accumulator:compute
		                total_accumulator:compute;

[Module:tonemapping] path = modules/tonemapping.rg;
	dependency = accumulation/compute/rp;

	[DescriptorSet:tonemapping/compute/desc]
		textures = total_accumulator:compute;
		storageimages = imgui/output:compute;

[Module:imgui] path = modules/imgui.rg;
#	final_pass = accumulation_tonemapping/overlay/rp;
	final_pass = tonemapping/compute/rp;