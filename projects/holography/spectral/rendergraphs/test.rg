[Image:phase_accumbuffer]
	format                       = rgba32;
	arraysize					 = 8;
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba16;

[Buffer:spectral_lights]
	hostvisible = true;

[Buffer:aperture_settings]  hostvisible = true;
[Buffer:waveoptic_settings] hostvisible = true;

[DescriptorSet:test]
	ubos           = waveoptic_settings:compute;
	storagebuffers = spectral_lights:compute aperture_settings:compute;
	storageimages  = phase_accumbuffer:compute;

[Include:imgui] path = modules/imgui.rg;
