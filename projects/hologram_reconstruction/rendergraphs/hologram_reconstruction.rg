[Module:spectral_settings] path = modules/spectral_settings.rg;

[Module:aperture] path = modules/paintable_aperture.rg;
	[Image:aperture/aperture]
		size = 4096 4096;
		transfer_source = true;
		format = r32;

	[DescriptorSet:output_aperture]
		textures = aperture/aperture:allgraphics;

[Buffer:lights] hostvisible = true;

[Buffer:common_state] hostvisible = true;

[Module:hologram_reconstruction] path = modules/compute.rg;
	shaderpath = shaders/hologram_reconstruction.comp.spv;

	[Image:reconstruction]
		size = 1024 1024;
		transfer_source = true;
		format = rg32;

	[DescriptorSet:hologram_reconstruction/desc]
		ubos 		  = common_state:compute;
		textures 	  = aperture/aperture:compute;
		ubos 		  = lights:compute
						spectral_settings/aperture_settings:compute;
		storageimages = reconstruction:compute;

[Module:cx_to_radiance] path = modules/compute.rg;
	shaderpath = shaders/cx_to_radiance.comp.spv;
	dependency = hologram_reconstruction/rp;

	[Image:radiance]
		format 						 = r32;
		levels 						 = full;
		inherit_swapchain_resolution = false;
		per_swapchain_image			 = false;
		size 						 = 1024 1024;

	[DescriptorSet:cx_to_radiance/desc]
		textures 	  = reconstruction:compute;
		storageimages = radiance:compute;

[Module:normalize_radiance] path = modules/tx_normalize.rg;
	dependencies = cx_to_radiance/rp;
	image_in = reconstruction;
	image_out = imgui/output;

######## Imgui output
## Buffers for the GUI itself
[Module:imgui] path = modules/imgui.rg;
	final_pass = normalize_radiance/normalize/rp;

	[Image:imgui/output]
		inherit_swapchain_resolution = false;
		per_swapchain_image			 = false;
		transfer_source				 = true;
		size						 = 1024 1024;
		format						 = r32;
