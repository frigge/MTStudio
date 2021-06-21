[Include:scene_geometry] path = modules/geometry.rg;

[Include:pbr_materials] path = modules/materials.rg;

[Include:hologram] path = modules/hologram2.rg;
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
		size                         = 2048 2048;

	[DescriptorSet:output_speckle_accumulation]
		textures = speckle_accumulation:allgraphics;

[Include:cx_to_radiance] path = modules/compute.rg;
	shaderpath = shaders/cx_to_radiance.comp.spv;
	dependency = hologram/speckle/rp;

	[DescriptorSet:cx_to_radiance/desc]
		textures      = speckle_accumulation:compute;
		storageimages = radiance:compute;

	[Image:radiance] 
		format 						 = rgba32;
		# levels						 = full;
		inherit_swapchain_resolution = false;
		per_swapchain_image          = false;
		# transfer_source         	 = true;
		size                         = 2048 2048;

	[DescriptorSet:output_radiance]
		textures = radiance:allgraphics;

[Include:tonemapping] path = compute.rg;
	shaderpath = shaders/tonemapping.comp.spv;
	dependency = cx_to_radiance/rp;

	[DescriptorSet:tonemapping/desc]
		textures      = radiance:compute;
		storageimages = imgui/output:compute;


######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	final_pass = tonemapping/rp;

	[Image:imgui/output]
		inherit_swapchain_resolution = false;
		transfer_source              = true;
		size                         = 2048 2048;
		# format                       = rgba32;