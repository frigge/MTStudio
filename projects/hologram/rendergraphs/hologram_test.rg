[Module:scene_geometry] path = modules/geometry.rg;

[Module:pbr_materials] path = modules/materials.rg;

[Module:hologram] path = modules/hologram.rg;
	scene_geometry       = scene_geometry;
	common_state         = common_state;
	spectral_settings    = spectral_settings;
	lights               = lights;
	speckle_accumulation = speckle_accumulation;

	[Buffer:lights]       hostvisible = true;
	[Buffer:common_state] hostvisible = true;

	[Module:spectral_settings] path = modules/spectral_settings.rg;

	[Image:speckle_accumulation]
		per_swapchain_image          = false;
		inherit_swapchain_resolution = false;
		format                       = rgba32;
		transfer_source         	 = true;
		size                         = 4096 4096;

	[DescriptorSet:output_speckle_accumulation]
		textures = speckle_accumulation:allgraphics;

[Module:cx_to_radiance] path = modules/compute.rg;
	shaderpath = shaders/cx_to_radiance.comp.spv;
	dependency = hologram/speckle/rp;

	[DescriptorSet:cx_to_radiance/desc]
		textures      = speckle_accumulation:compute;
		storageimages = radiance:compute;
		# storageimages = imgui/output:compute;

	[Image:radiance] 
		format 						 = rgba32;
		levels						 = full;
		inherit_swapchain_resolution = false;
		per_swapchain_image          = false;
		transfer_source         	 = true;
		size                         = 4096 4096;

	[DescriptorSet:output_radiance]
		textures = radiance:allgraphics;

[Module:normalize_radiance] path = modules/tx_normalize.rg;
	dependencies = cx_to_radiance/rp;
	image_in = radiance;
	image_out = imgui/output;

[Module:cx_to_phase_amplitude] path = modules/compute.rg;
	shaderpath = shaders/cx_to_phase_amplitude.comp.spv;
	dependency = hologram/speckle/rp;

	[DescriptorSet:cx_to_phase_amplitude/desc]
		textures = speckle_accumulation:compute;
		storageimages = phase:compute amplitude:compute;

	[DescriptorSet:output_phase]
		textures = phase:allgraphics;

	[DescriptorSet:output_amplitude]
		textures = amplitude:allgraphics;

	[Image:phase]
		inherit_swapchain_resolution = false;
		per_swapchain_image          = false;
		transfer_source              = true;
		size                         = 4096 4096;
		format                       = r32;

	[Image:amplitude]
		inherit_swapchain_resolution = false;
		per_swapchain_image          = false;
		transfer_source              = true;
		size                         = 4096 4096;
		format                       = r32;


#### Tonemapping is wonky right now
# [Module:tonemapping] path = modules/compute.rg;
# 	shaderpath = shaders/tonemapping.comp.spv;
# 	dependency = cx_to_radiance/rp;

# 	[DescriptorSet:tonemapping/desc]
# 		textures      = radiance:compute;
# 		storageimages = imgui/output:compute;

######## Imgui output
## Buffers for the GUI itself
[Module:imgui] path = modules/imgui.rg;
	final_pass = normalize_radiance/normalize/rp cx_to_phase_amplitude/rp;

	[Image:imgui/output]
		inherit_swapchain_resolution = false;
		per_swapchain_image          = false;
		transfer_source              = true;
		size                         = 4096 4096;
		format                       = rgba32;