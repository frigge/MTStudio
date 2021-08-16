[Include:scene_geometry] path = modules/geometry.rg;
[Include:pbr_materials] path = modules/materials.rg;

[Include:rays_closesthit] path = modules/rt_rays.rg;
[Include:rays_anyhit] path = modules/rt_rays.rg;
[Include:hits] path = modules/hits.rg;
[Include:miss] path = modules/sd_hits.rg;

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
	format                       = r16;
	inherit_swapchain_resolution = true;
[Image:radiance]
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
[DescriptorSet:output_radiance]
	textures = radiance:allgraphics;

[DescriptorSet:pt_common]
	storageimages  = throughput_brdf:compute
	                 throughput_light:compute
	                 probability_brdf:compute
	                 probability_light:compute
	                 path_length:compute;
	storagebuffers = settings:compute;


[Include:init] path = modules/compute.rg;
	shaderpath = shaders/pt_init.comp.spv;

	[DescriptorSet:init/desc]
		storageimages = path_length:compute
		                throughput_brdf:compute
		                path_accumulator:compute;

[Include:ray_generation] path = modules/compute.rg;
	shaderpath = shaders/primary_rays.comp.spv;
	dependency = init/rp;

	[DescriptorSet:ray_generation/desc]
		ubos = scene_geometry/vp:compute;

	[Pipeline:ray_generation/pipe]
		descriptorsets = ray_generation/desc
		                 rays_closesthit/desc;

[Include:camera_rays] path = modules/raytracing.rg;
	dependency     = ray_generation/rp;
	scene_geometry = scene_geometry;
	accel          = accel;
	rays           = rays_closesthit/desc_read_only;
	hits           = hits/desc;

[Buffer:instancedata]
	transfer_destination = true;

[AccelerationStructure:accel]
	asset           = scene_geometry/scene;
	instancedata    = instancedata;
	transformations = scene_geometry/transformations;

[Include:extension] path = modules/pt_extension.rg;
	radiance       = radiance;
	rt_rays        = rt_rays;
	rt_hits        = rt_hits;
	sd_rays        = sd_rays;
	sd_hits        = sd_hits;
	materials      = pbr_materials/materials;
	pt_common      = pt_common;
	scene_geometry = scene_geometry;
	pt_common      = pt_common;
	accel          = accel;
	area_lights    = area_lights;

#[Include:accumulation_tonemapping] path = modules/accumulation_tonemapping.rg;
#	render_after   = light/rp;
#	input_radiance = radiance;
#	output         = imgui/output;
#	common_state   = scene_geometry/common_state;
#	gbuffer        = hits;
#	scene_module   = scene_geometry;

[Image:total_accumulator]
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba32;
	transfer_source              = true;

[Include:accumulation] path = modules/accumulation.rg;
	[DescriptorSet:accumulation/compute/desc]
		ubos          = scene_geometry/common_state:compute;
		storageimages = radiance:compute
		                total_accumulator:compute;

[Include:tonemapping] path = modules/tonemapping.rg;
	dependency = accumulation/compute/rp;

	[DescriptorSet:tonemapping/compute/desc]
		textures = total_accumulator:compute;
		storageimages = imgui/output:compute;

[Include:imgui] path = modules/imgui.rg;
#	final_pass = accumulation_tonemapping/overlay/rp;
	final_pass = tonemapping/compute/rp;