[Image:aperture]
	size 						 = 4096 4096;
	transfer_source	   		     = true;
	transfer_destination		 = true;
	inherit_swapchain_resolution = false;
	per_swapchain_image			 = false;
	format 						 = r32;

[DescriptorSet:output_aperture]
	textures = aperture:allgraphics;

[Include:hologram_reconstruction] path = modules/compute.rg;
	shaderpath = shaders/hologram_reconstruction.comp.spv;

	[Image:reconstruction_accumulation]
		size 						 = 1024 1024;
		transfer_source 			 = true;
		inherit_swapchain_resolution = false;
		per_swapchain_image			 = false;
		format 						 = rgba32;

	[DescriptorSet:output_reconstruction_accumulation]
		textures = reconstruction:allgraphics;

	[Buffer:common_state] hostvisible = true;
	[Buffer:lights] hostvisible = true;
	[Buffer:recon_parameters] hostvisible = true;

	[DescriptorSet:hologram_reconstruction/desc]
		textures 	   = aperture:compute;
		storagebuffers = lights:compute;
		ubos 		   = common_state:compute
						 recon_parameters:compute;
		storageimages  = reconstruction_accumulation:compute;

[Include:hologram_reconstruction_scaling] path = modules/compute.rg;
	shaderpath = shaders/hologram_reconstruction_scaling.comp.spv;
	dependency = hologram_reconstruction/rp;

	[Image:reconstruction]
		inherit_swapchain_resolution = false;
		size						 = 1024 1024;
		transfer_source				 = true;
		per_swapchain_image			 = false;
		format						 = rgba32;

	[DescriptorSet:output_reconstruction]
		textures = reconstruction_accumulation:allgraphics;

	[DescriptorSet:hologram_reconstruction_scaling/desc]
		textures	   = reconstruction_accumulation:compute;
		storagebuffers = lights:compute;
		ubos		   = common_state:compute
						 recon_parameters:compute;
		storageimages  = reconstruction:compute;

[Include:cx_to_radiance] path = modules/compute.rg;
	shaderpath = shaders/cx_to_radiance.comp.spv;
	dependency = hologram_reconstruction_scaling/rp;

	[Image:radiance]
		format 						 = r32;
		inherit_swapchain_resolution = false;
		per_swapchain_image			 = false;
		size 						 = 1024 1024;

	[DescriptorSet:cx_to_radiance/desc]
		textures 	  = reconstruction:compute;
		storageimages = radiance:compute;

	[DescriptorSet:output_radiance]
		textures = radiance:allgraphics;

[Include:normalize_radiance] path = modules/tx_normalize.rg;
	dependency	 = cx_to_radiance/rp;
	image_in 	 = radiance;
	buffer_image = evaluation_buffer;
	image_out 	 = imgui/output;

	[Image:evaluation_buffer]
		format 				 = rgba32;
		size				 = 1024 1024;
		transfer_destination = true;
		sampled				 = true;
		levels				 = full;

	[DescriptorSet:output_evaluation_buffer]
		textures = evaluation_buffer:allgraphics;

######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	final_pass = normalize_radiance/normalize/rp;
	# final_pass = cx_to_radiance/rp;

	[Image:imgui/output]
		inherit_swapchain_resolution = false;
		per_swapchain_image			 = false;
		transfer_source				 = true;
		size						 = 1024 1024;
		format						 = r32;
