[Image:aperture]
	size 						 = 4096 4096;
	transfer_source	   		     = true;
	transfer_destination		 = true;
	inherit_swapchain_resolution = false;
	per_swapchain_image			 = false;
	format 						 = r32;

[DescriptorSet:output_aperture]
	textures = aperture:allgraphics;

[Module:hologram_reconstruction] path = modules/compute.rg;
	shaderpath = shaders/hologram_reconstruction.comp.spv;

	[Image:reconstruction]
		size 						 = 1024 1024;
		transfer_source 			 = true;
		inherit_swapchain_resolution = false;
		per_swapchain_image			 = false;
		format 						 = rgba32;

	[DescriptorSet:output_reconstruction]
		textures = reconstruction:allgraphics;

	[Buffer:common_state] hostvisible = true;
	[Buffer:lights] hostvisible = true;
	[Buffer:recon_parameters] hostvisible = true;

	[DescriptorSet:hologram_reconstruction/desc]
		textures 	   = aperture:compute;
		storagebuffers = lights:compute;
		ubos 		   = common_state:compute
						 recon_parameters:compute;
		storageimages  = reconstruction:compute;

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
		storageimages = imgui/output:compute;

# [Module:normalize_radiance] path = modules/tx_normalize.rg;
# 	dependencies = cx_to_radiance/rp;
# 	image_in = reconstruction;
# 	image_out = imgui/output;

######## Imgui output
## Buffers for the GUI itself
[Module:imgui] path = modules/imgui.rg;
	# final_pass = normalize_radiance/normalize/rp;
	final_pass = cx_to_radiance/rp;

	[Image:imgui/output]
		inherit_swapchain_resolution = false;
		per_swapchain_image			 = false;
		transfer_source				 = true;
		size						 = 1024 1024;
		format						 = r32;
