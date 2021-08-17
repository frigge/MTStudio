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
[Buffer:lights] hostvisible = true;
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
	format                       = r8;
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
		                radiance:compute;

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
	rays           = rays_closesthit;
	hits           = hits;

[Include:first_anyhit] path = modules/shadow.rg;
	dependency     = ray_generation/rp;
	scene_geometry = scene_geometry;
	accel          = accel;
	rays           = rays_closesthit;
	miss           = miss;

[Include:extension] path = modules/pt_extension.rg;
	radiance        = radiance;
	rays_closesthit = rays_closesthit;
	rays_anyhit     = rays_anyhit;
	hits            = hits;
	miss            = miss;
	materials       = pbr_materials/materials;
	pt_common       = pt_common;
	scene_geometry  = scene_geometry;
	accel           = accel;
	lights          = lights;
	area_lights     = area_lights;

#[Include:accumulation_tonemapping] path = modules/accumulation_tonemapping.rg;
#	render_after   = light/rp;
#	input_radiance = radiance;
#	output         = imgui/output;
#	common_state   = scene_geometry/common_state;
#	gbuffer        = hits;
#	scene_module   = scene_geometry;

[Image:accumulator]
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba32;
	transfer_source              = true;

[Include:accumulation] path = modules/accumulation.rg;
	dependency = camera_rays/rp
	             first_anyhit/rp;

	[DescriptorSet:accumulation/compute/desc]
		ubos          = scene_geometry/vp:compute
		                scene_geometry/common_state:compute;
		storageimages = radiance:compute
		                accumulator:compute;

[Include:tonemapping] path = modules/tonemapping.rg;
	dependency = accumulation/compute/rp;

	[DescriptorSet:tonemapping/compute/desc]
		textures = accumulator:compute;
		storageimages = imgui/output:compute;

[Include:imgui] path = modules/imgui.rg;
#	final_pass = accumulation_tonemapping/overlay/rp;
	final_pass = tonemapping/compute/rp;