[Include:spectral_settings] path = modules/spectral_settings.rg;

[Image:aperture_cx]
	size   = 2048 2048;
	format = rg16;
	levels = all;

[Image:aperture_cx_filtered]
	size   = 2048 2048;
	levels = 2;
	format = rg16;

[Include:aperture] path = modules/paintable_aperture.rg;
	[Image:aperture/aperture]
		size            = 2048 2048;
		format          = r32;
		transfer_source = true;

[Include:aperture_to_cx] path = modules/compute.rg;
	shaderpath = shaders/ias_init.comp.spv;

	[DescriptorSet:aperture_to_cx/desc]
		textures      = aperture/aperture:compute;
		storageimages = aperture_cx:compute;

[Image:debug]
	per_swapchain_image = false;
	size                = 1024 1024;
	format              = rgba8;

[DescriptorSet:debug]
	storageimages = debug:compute;

[DescriptorSet:output_debug]
	textures = debug:allgraphics;

[Buffer:common_state] hostvisible = true;

[Include:cx_convolution] path = modules/cx_convolution.rg;
	dependency         = aperture_to_cx/rp;
	size               = 2048;
	cx                 = aperture_cx;
	cx_filtered        = aperture_cx_filtered;
	waveoptic_settings = spectral_settings/waveoptic_settings;
	spectral_lights    = spectral_settings/spectral_lights;
	settings           = spectral_settings/aperture_settings;
	lights             = lights;
	common_state       = common_state;

	[Pipeline:cx_convolution/kernel/pipe]
		descriptorsets = cx_convolution/kernel/desc debug;

[DescriptorSet:output_aperture_cx]
	textures = aperture_cx:allgraphics;

[DescriptorSet:output_aperture_cx_filtered]
	textures = aperture_cx_filtered:allgraphics;

[Buffer:lights]       hostvisible = true;

[Image:radiance]
	size                         = 1024 1024;
	format                       = r32;
	inherit_swapchain_resolution = false;
	per_swapchain_image          = false;

[DescriptorSet:output_radiance]
	textures = radiance:allgraphics;

[Include:cx_to_radiance] path = modules/cx_to_radiance.rg;
	# dependency = cx_convolution/upsample/rp;
	dependency = cx_convolution/kernel/rp;
	cx         = aperture_cx_filtered:compute;
	radiance   = radiance:compute;

[Image:accumulation]
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba32;
	transfer_source              = true;

[Include:accumulation] path = modules/xma.rg;
	dependency = cx_to_radiance/compute_module/rp;

	[DescriptorSet:accumulation/compute/desc]
		ubos          = common_state:compute;
		storageimages = radiance:compute accumulation:compute;

[Include:tonemapping] path = modules/tonemapping.rg;
	dependency = accumulation/compute/rp;

	[DescriptorSet:tonemapping/compute/desc]
		textures      = accumulation:compute;
		storageimages = imgui/output:compute;

######## Imgui output
[Include:imgui] path = modules/imgui.rg;
	final_pass = tonemapping/compute/rp;

	[Image:imgui/output]
		inherit_swapchain_resolution = false;
		size                         = 1024 1024;

[DescriptorSet:output_imgui_fonts]
	textures = imgui/fonts:allgraphics;