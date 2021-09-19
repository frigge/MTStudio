[Include:scene_geometry] path = modules/geometry.rg;

[Include:pbr_materials] path = modules/materials.rg;

[Include:hologram] path = modules/hologram.rg;
	scene_geometry       = scene_geometry;
	common_state         = common_state;
	spectral_settings    = spectral_settings;
	lights               = lights;
	speckle_accumulation = speckle_accumulation;

	[Buffer:lights]       hostvisible = true;
	[Buffer:common_state] hostvisible = true;

	[Include:spectral_settings] path = modules/spectral_settings.rg;

	[Image:speckle_accumulation]
		per_swapchain_image          = false;
		inherit_swapchain_resolution = false;
		format                       = rgba32;
		transfer_source         	 = true;
		size                         = 4096 4096;

	[DescriptorSet:output_speckle_accumulation]
		textures = speckle_accumulation:allgraphics;

[Include:hologram_reference_wave_scaling] path = modules/compute.rg;
	shaderpath = shaders/hologram_reference_wave_scaling.comp.spv;
	dependency = hologram/speckle/rp;

	[Image:interference_pattern]
		inherit_swapchain_resolution = false;
		per_swapchain_image			 = false;
		format						 = rgba32;
		transfer_source				 = true;
		size						 = 4096 4096;

	[DescriptorSet:output_interference_pattern]
		textures = interference_pattern:allgraphics;

	[DescriptorSet:hologram_reference_wave_scaling/desc]
		ubos 		   = scene_geometry/vp:compute
			   			 common_state:compute
			   			 spectral_settings/waveoptic_settings:compute;
		storagebuffers = lights:compute
						 spectral_settings/spectral_lights:compute
						 spectral_settings/aperture_settings:compute;
		textures	   = speckle_accumulation:compute;
		storageimages  = interference_pattern:compute;


[Include:cx_to_radiance] path = modules/compute.rg;
	shaderpath = shaders/cx_to_radiance.comp.spv;
	dependency = hologram_reference_wave_scaling/rp;

	[DescriptorSet:cx_to_radiance/desc]
		textures      = interference_pattern:compute;
		storageimages = radiance:compute;

	[Image:radiance] 
		format 						 = rgba32;
		inherit_swapchain_resolution = false;
		per_swapchain_image          = false;
		transfer_source         	 = true;
		size                         = 4096 4096;

	[DescriptorSet:output_radiance]
		textures = radiance:allgraphics;

[Include:normalize_radiance] path = modules/tx_normalize.rg;
	dependency   = cx_to_radiance/rp;
	image_in     = radiance;
	buffer_image = evaluation_buffer;
	image_out    = imgui/output;

	[Image:evaluation_buffer]
		format 				 = rgba32;
		size				 = 4096 4096;
		transfer_destination = true;
		sampled				 = true;
		levels				 = full;

[Include:cx_to_phase_amplitude] path = modules/compute.rg;
	shaderpath = shaders/cx_to_phase_amplitude.comp.spv;
	dependency = hologram/speckle/rp;

	[DescriptorSet:cx_to_phase_amplitude/desc]
		textures = interference_pattern:compute;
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

######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	final_pass = normalize_radiance/normalize/rp cx_to_phase_amplitude/rp;

	[Image:imgui/output]
		inherit_swapchain_resolution = false;
		per_swapchain_image          = false;
		transfer_source              = true;
		size                         = 4096 4096;
		format                       = rgba32;