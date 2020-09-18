[Module:scene_geometry] path = modules/geometry.rg;

[Module:gbuffer] path = modules/gbuffer.rg;
	asset = scene_geometry/scene;
	[DescriptorSet:gbuffer/desc]
		ubos           = scene_geometry/vp:allgraphics
		                 common_state:allgraphics;
		storagebuffers = scene_geometry/transformations:allgraphics;

	[Shader:gbuffer/frag]
		path = shaders/gbuffer_no_textures.frag.spv;

[Module:pbr_materials] path = modules/materials.rg;

[Buffer:heights] hostvisible = true;

[Buffer:lights] hostvisible = true;

[Buffer:spectral_lights] hostvisible = true;

[Buffer:common_state] hostvisible = true;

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

[Module:compute_turbulence] path = modules/compute.rg;
	[Shader:compute_turbulence/shader] path = shaders/sine.comp.spv;
	[DescriptorSet:compute_turbulence/desc] storageimages = aperture:compute;

[Module:deferred_compute] path = modules/compute.rg;
	[Shader:deferred_compute/shader]
		path = shaders/surface_diffraction_deferred.comp.spv;

	[DescriptorSet:deferred_compute/desc]
		ubos           = scene_geometry/vp:compute
		                 common_state:compute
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

	[RenderPass:deferred_compute/rp]
		# dependencies = gbuffer/gbuffer compute_turbulence/rp;
		dependencies = gbuffer/gbuffer;

[Module:accumulation] path = modules/accumulation.rg;
	[RenderPass:accumulation/compute/rp]
		dependencies = deferred_compute/rp;

	[DescriptorSet:accumulation/compute/desc]
		ubos          = scene_geometry/vp:compute common_state:compute;
		storageimages = raw_image:compute accumulation:compute;

[Module:tonemapping] path = modules/tonemapping.rg;
	[RenderPass:tonemapping/compute/rp]
		dependencies = accumulation/compute/rp;

	[DescriptorSet:tonemapping/compute/desc]
		storageimages = accumulation:compute imgui/output:compute;

[Module:imgui] path = ../rendergraphs/modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = tonemapping/compute/rp;
		# dependencies = deferred_compute/rp;
