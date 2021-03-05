[Module:scene_geometry] path = modules/geometry.rg;

[Buffer:lights]       hostvisible = true;
[Buffer:common_state] hostvisible = true;

[Module:spectral_settings] path = modules/spectral_settings.rg;

[Image:speckle_accumulation]
	per_swapchain_image          = false;
	inherit_swapchain_resolution = false;
	format                       = rgba32;
	transfer_destination         = true;
	size                         = 1024 1024;

[DescriptorSet:output_speckle_accumulation]
	textures = speckle_accumulation:allgraphics;

[Module:pbr_materials] path = modules/materials.rg;

[Module:hologram] path = modules/hologram.rg;
	scene_geometry       = scene_geometry;
	common_state         = common_state;
	spectral_settings    = spectral_settings;
	lights               = lights;
	speckle_accumulation = speckle_accumulation;

[Image:radiance] format = rgba32;
	inherit_swapchain_resolution = false;
	per_swapchain_image          = false;
	size                         = 1024 1024;

[DescriptorSet:output_radiance]
	textures = radiance:allgraphics;

[Module:cx_to_radiance] path = modules/compute.rg;
	shaderpath = shaders/cx_to_radiance.comp.spv;
	dependency = hologram/speckle/rp;

	[DescriptorSet:cx_to_radiance/desc]
		textures      = speckle_accumulation:compute;
		storageimages = radiance:compute output_debug:compute;

	[DescriptorSet:output_debug]
		textures = output_debug:allgraphics;

	[Image:output_debug]
		inherit_swapchain_resolution = false;
		per_swapchain_image          = false;
		transfer_source              = true;
		size                         = 1024 1024;
		format                       = rgba32;

[Module:cx_to_phase_amplitude] path = modules/compute.rg;
	shaderpath = shaders/cx_to_phase_amplitude.comp.spv;
	dependency = hologram/speckle/rp;

	[DescriptorSet:cx_to_phase_amplitude/desc]
		textures = speckle_accumulation:compute;
		storageimages = output_phase:compute output_amplitude:compute;

	[DescriptorSet:output_phase]
		textures = output_phase:allgraphics;

	[DescriptorSet:output_amplitude]
		textures = output_amplitude:allgraphics;

	[Image:output_phase]
		inherit_swapchain_resolution = false;
		per_swapchain_image          = false;
		transfer_source              = true;
		size                         = 1024 1024;
		format                       = r32;

	[Image:output_amplitude]
		inherit_swapchain_resolution = false;
		per_swapchain_image          = false;
		transfer_source              = true;
		size                         = 1024 1024;
		format                       = r32;

[Module:tonemapping] path = modules/compute.rg;
	shaderpath = shaders/tonemapping.comp.spv;
	dependency = cx_to_radiance/rp cx_to_phase_amplitude/rp;

	[DescriptorSet:tonemapping/desc]
		textures      = radiance:compute;
		storageimages = imgui/output:compute;

######## Imgui output
## Buffers for the GUI itself
[Module:imgui] path = modules/imgui.rg;
	final_pass = tonemapping/rp;

	[Image:imgui/output]
		inherit_swapchain_resolution = false;
		per_swapchain_image          = false;
		transfer_source              = true;
		size                         = 1024 1024;
		format                       = rgba32;