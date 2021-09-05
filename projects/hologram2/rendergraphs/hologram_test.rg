[Ignore:values] size = 1024;

[Include:scene_geometry] path = modules/geometry.rg;

[Include:pbr_materials] path = modules/materials.rg;
[Include:hits] path = modules/hits.rg;

[Buffer:viewports]      hostvisible = true;
[Buffer:viewport_setup] hostvisible = true;
[Include:viewport_generation] path = modules/compute.rg;
	shaderpath = shaders/viewport_generation.comp.spv;

	[Pipeline:viewport_generation/pipe]
		descriptorsets = scene_geometry/common_state
		                 viewport_generation/desc;

	[DescriptorSet:viewport_generation/desc]
		storagebuffers = viewports:compute
		                 viewport_setup:compute;

[Shader:geom] path = shaders/multi_viewport_gbuffer.geom.spv;
[Include:gbuffer] path = modules/gbuffer.rg;
	asset = scene_geometry/scene;
	hits  = hits;

	[Shader:gbuffer/vert] path = shaders/multi_viewport_gbuffer.vert.spv;

	[Pipeline:gbuffer/pipeline]
	    descriptorsets = scene_geometry/common_state
		                 pbr_materials/materials
						 gbuffer/desc;
		shaders =        gbuffer/vert:vertex:main
		                 geom:geometry:main
				         gbuffer/frag:fragment:main;
		pushconstants =  4:allgraphics;

	[DescriptorSet:gbuffer/desc]
		storagebuffers = scene_geometry/transformations:allgraphics
						viewports:allgraphics;

	[RenderPass:gbuffer/gbuffer]
		dependencies = viewport_generation/rp;
		size         = $Ignore:values:size $Ignore:values:size;

[Include:hologram] path = modules/hologram2.rg;
	viewports            = viewports;
	hits                 = hits;
	dependency           = gbuffer/gbuffer;
	scene_geometry       = scene_geometry;
	spectral_settings    = spectral_settings;
	lights               = lights;
	speckle_accumulation = speckle_accumulation;
	size                 = $Ignore:values:size;

[Buffer:lights] hostvisible = true;

[Image:speckle_accumulation]
	per_swapchain_image          = false;
	inherit_swapchain_resolution = false;
	format                       = rgba32;
	transfer_source         	 = true;
	size                         = $Ignore:values:size $Ignore:values:size;

[DescriptorSet:output_speckle_accumulation]
	textures = speckle_accumulation:allgraphics;

[Include:cx_to_radiance] path = modules/compute.rg;
	shaderpath = shaders/cx_to_radiance.comp.spv;
	dependency = hologram/speckle/rp;

	[RenderPass:cx_to_radiance/rp]
		inherit_swapchain_resolution = false;
		size                         = $Ignore:values:size $Ignore:values:size;

	[DescriptorSet:cx_to_radiance/desc]
		textures      = speckle_accumulation:compute;
		storageimages = radiance:compute;

[Image:radiance] 
	format 						 = rgba32;
	inherit_swapchain_resolution = false;
	per_swapchain_image          = false;
	size                         = $Ignore:values:size $Ignore:values:size;

[DescriptorSet:output_radiance]
	textures = radiance:allgraphics;

[Include:tonemapping] path = compute.rg;
	shaderpath = shaders/tonemapping.comp.spv;
	dependency = cx_to_radiance/rp;

	[RenderPass:tonemapping/rp]
		inherit_swapchain_resolution = false;
		size                         = $Ignore:values:size $Ignore:values:size;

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
		size                         = $Ignore:values:size $Ignore:values:size;
		# format                       = rgba32;