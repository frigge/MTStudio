
[Image:aperture]
	inherit_swapchain_resolution = false;
	format                       = r32;
	size                         = 256 256;

[Image:aperture_partition_tmp]
	inherit_swapchain_resolution = false;
	format                       = r32;
	size                         = 256 256;
	transfer_destination         = true;
	transfer_source              = true;
	levels                       = full;

[Image:diffraction_out]
	inherit_swapchain_resolution = false;
	format                       = rgba16;
	size                         = 256 256;

[DescriptorSet:output_diffraction]
	textures = diffraction_out:allgraphics;

[Buffer:quad_locations]
	hostvisible = true;

[Buffer:settings]
	hostvisible = true;

[Include:spectral_settings] path = modules/spectral_settings.rg;

[Include:aperture_partitioning] path = modules/compute.rg;
	shaderpath = shaders/aperture_partitioning.comp.spv;

	[DescriptorSet:aperture_partitioning/desc]
		textures       = aperture:compute;
		storageimages  = aperture_partition_tmp<0,8>:compute;
		storagebuffers = quad_locations:compute
		                 spectral_settings/aperture_settings:compute;

	[Pipeline:aperture_partitioning/pipe]
		pushconstants = 4:compute;

[DescriptorSet:output_aperture]
	textures = aperture:allgraphics;

[DescriptorSet:aperture]
	textures = aperture:allgraphics;

[Buffer:lights] hostvisible = true;

[Image:debug] format = rgba32;
	size = 256 256;

[DescriptorSet:output_debug]
	textures = debug:allgraphics;

[Include:aperture_diffraction] path = modules/compute.rg;
	shaderpath = shaders/aperture_evaluation.comp.spv;
	dependency = aperture_partitioning/rp;

	[DescriptorSet:aperture_diffraction/desc]
		storagebuffers = quad_locations:compute
		                 lights:compute
		                 spectral_settings/spectral_lights:compute
		                 spectral_settings/aperture_settings:compute;

		ubos = settings:compute;

		storageimages  = diffraction_out:compute
		                 debug:compute;

######## Imgui output
[Include:imgui] path = modules/imgui.rg;
	final_pass = aperture_diffraction/rp;
