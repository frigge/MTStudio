[Include:scene_geometry] path = modules/geometry.rg;

[Include:gbuffer] path = modules/gbuffer.rg;
	asset = scene_geometry/scene;
	[Pipeline:gbuffer/pipe]
        descriptorsets = scene_geometry/common_state gbuffer/desc;

	[DescriptorSet:gbuffer/desc]
		storagebuffers = scene_geometry/transformations:allgraphics;

	[Shader:gbuffer/frag]
		path = shaders/gbuffer_no_textures.frag.spv;

[Include:pbr_materials] path = modules/materials.rg;

[Buffer:heights] hostvisible = true;

[Buffer:lights] hostvisible = true;

[Buffer:spectral_lights] hostvisible = true;

[Buffer:waveoptic_settings] hostvisible = true;

[Image:raw_image]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[Image:accumulation]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[Image:wavefront_accumulation]
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba32;

[Image:aperture]
	per_swapchain_image          = false;
	inherit_swapchain_resolution = false;
	format                       = r32;
	size                         = 256 256;
	transfer_destination         = true;

[DescriptorSet:aperture]
	textures = aperture:allgraphics;

[Include:compute_turbulence] path = modules/compute.rg;
	shaderpath = shaders/sine.comp.spv;
	[DescriptorSet:compute_turbulence/desc] storageimages = aperture:compute;

[Include:deferred_compute] path = modules/compute.rg;
	shaderpath = shaders/surface_diffraction_deferred.comp.spv;
	dependency = gbuffer/gbuffer;

	[DescriptorSet:deferred_compute/desc]
		ubos           = scene_geometry/vp:compute
		                 scene_geometry/common_state:compute
		                 waveoptic_settings:compute;
		textures       = gbuffer/normal:compute
		                 gbuffer/position:compute
		                 gbuffer/uv:compute
		                 aperture:compute;
		storageimages  = gbuffer/objectidx:compute
		                 raw_image:compute
		                 wavefront_accumulation:compute;
		storagebuffers = pbr_materials/albedo:compute
		                 pbr_materials/roughness:compute
		                 heights:compute
		                 lights:compute
						 spectral_lights:compute;

[Include:accumulation] path = modules/accumulation.rg;
	dependency = deferred_compute/rp;

	[DescriptorSet:accumulation/compute/desc]
		ubos          = scene_geometry/vp:compute scene_geometry/common_state:compute;
		storageimages = raw_image:compute accumulation:compute;

[Include:tonemapping] path = modules/tonemapping.rg;
	dependency = accumulation/compute/rp;

	[DescriptorSet:tonemapping/compute/desc]
		storageimages = accumulation:compute imgui/output:compute;

[Include:imgui] path = ../rendergraphs/modules/imgui.rg;
	final_pass = tonemapping/compute/rp;
