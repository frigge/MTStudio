[Module:scene_geometry] path = modules/geometry.rg;

[Shader:vert] path = shaders/forward.vert.spv;
[Shader:frag] path = shaders/forward.frag.spv;

[Buffer:lights]       hostvisible = true;
[Buffer:common_state] hostvisible = true;

[Module:spectral_settings] path = modules/spectral_settings.rg;

[Image:aperture]
	format = r32;
	size = 1024 1024;

[Image:speckle_accumulation]
	per_swapchain_image          = false;
	inherit_swapchain_resolution = false;
	format                       = rgba32;
	transfer_destination         = true;
	size                         = 1024 1024;

[DescriptorSet:output_speckle_accumulation]
	textures = speckle_accumulation:allgraphics;

[Module:hologram] path = modules/hologram.rg;
	scene_geometry    = scene_geometry;
	common_state      = common_state;
	spectral_settings = spectral_settings;
	lights = lights;
	speckle_accumulation = speckle_accumulation;

######## Imgui output
## Buffers for the GUI itself
[Module:imgui] path = modules/imgui.rg;
	final_pass = hologram/speckle/rp;

	[Image:imgui/output]
		inherit_swapchain_resolution = false;
		per_swapchain_image          = false;
		size                         = 1024 1024;
		format                       = rgba32;