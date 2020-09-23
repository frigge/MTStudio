[Module:scene_geometry] path = modules/geometry.rg;

[Image:aperture]
	per_swapchain_image          = false;
	inherit_swapchain_resolution = false;
	format                       = r32;
	size                         = 256 256;
	transfer_destination         = true;
	transfer_source              = true;
	levels                       = full;

[Image:diffraction_out]
	per_swapchain_image          = false;
	inherit_swapchain_resolution = false;
	format                       = rgba16;
	size                         = 256 256;
	transfer_destination         = true;

	
[DescriptorSet:output_mip_access_test_0]
	textures = aperture<1>:allgraphics;

[DescriptorSet:output_mip_access_test_1]
	textures = aperture<7>:allgraphics;
[Buffer:quad_locations]
	hostvisible = true;
	size = 524288;
	transfer_destination = true;

[Module:aperture_partitioning] path = modules/compute.rg;
	[DescriptorSet:aperture_partitioning/desc]
		storageimages = aperture<0,8>:compute;
		storagebuffers = quad_locations:compute;
	[Shader:aperture_partitioning/shader]
		path = shaders/aperture_partitioning.comp.spv;
	[Pipeline:aperture_partitioning/pipe]
		pushconstants = 4:compute;

[DescriptorSet:output_aperture]
	textures = aperture:allgraphics;

[DescriptorSet:aperture]
	textures = aperture:allgraphics;

[Buffer:waveoptic_settings] hostvisible = true;
[Buffer:common_state]       hostvisible = true;
[Buffer:lights]             hostvisible = true;
[Buffer:spectral_lights]    hostvisible = true;

[Buffer:aperture_settings] hostvisible = true;

[Module:aperture_diffraction] path = modules/compute.rg;
	[DescriptorSet:aperture_diffraction/desc]
		textures = aperture:compute;
		storageimages = diffraction_out:compute;
		storagebuffers = quad_locations:compute;
		storagebuffers = lights:compute;
		storagebuffers = spectral_lights:compute;
		storagebuffers = scene_geometry/vp:allgraphics;
		storagebuffers = common_state:allgraphics;
		storagebuffers = aperture_settings:allgraphics;
		storagebuffers = scene_geometry/transformations:allgraphics;
	[Shader:aperture_diffraction/shader]
		path = shaders/aperture_diffraction.comp.spv;
	[RenderPass:aperture_diffraction/rp]
		dependencies = aperture_partitioning/rp;

######## Imgui output
[Module:imgui] path = modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = aperture_diffraction/rp;

	[Image:imgui/output]
		transfer_source = true;
