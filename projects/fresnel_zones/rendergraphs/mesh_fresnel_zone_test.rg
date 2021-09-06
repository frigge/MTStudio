[Ignore:values] size = 1024;

[Buffer:zone_positions] hostvisible = true;
[Buffer:zone_indices]   hostvisible = true;

[VertexAttribute:zone_positions]
	buffer = zone_positions;
	format = rg32;

[Asset:zones]
	index_buffer = zone_indices;
	# indextype    = uint16;
	attributes   = zone_positions;

[Buffer:zone_plate_pos]    hostvisible = true;
[Buffer:zone_plate_size]   hostvisible = true;
[Buffer:zone_plate_weight] hostvisible = true;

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

[Include:cdf_images] path = modules/cdf_images.rg;
	[Image:cdf_images/pdf]
		size = $Ignore:values:size $Ignore:values:size;

[Include:compute_pdf] path = modules/compute.rg;
	shaderpath = shaders/pdf_from_visible_geometry.comp.spv;
	dependency = gbuffer/gbuffer;

	[RenderPass:compute_pdf/rp]
		inherit_swapchain_resolution = false;
		size                         = $Ignore:values:size $Ignore:values:size;

	[DescriptorSet:compute_pdf/desc]
		storageimages = hits/normal:compute
		                cdf_images/pdf:compute;

[Include:cdf_computation] path = modules/compute_cdf.rg;
	dependency    = compute_pdf/rp;
	pdf_image     = cdf_images/pdf;
	tmp_cdf_image = cdf_images/cdf_tmp;
	cdf_image     = cdf_images/cdf;

[Include:compute_positions] path = modules/importance_sample_points.rg;
	cdf_images = cdf_images/cdf_images;
	dependency = cdf_computation/cdf_v/rp;
	positions  = zone_plate_pos:compute;

[DescriptorSet:zone_desc]
	ubos           = lut_parameters:allgraphics;
	storagebuffers = zone_plate_pos:allgraphics
	                 zone_plate_size:vertex
	                 zone_plate_weight:fragment;
	textures       = lookup_table:fragment;
	sampler        = nearest;

[Shader:zone_pos_vert]
	path = shaders/zone_pos.vert.spv;

[Shader:zone_pattern_frag]
	path = shaders/zone_pattern.frag.spv;

[Pipeline:zones]
	type                = graphics;
	assets              = zones;
	color_blend_factors = one one;
	descriptorsets      = zone_desc
	                      aperture
						  hits/desc_read_only;
	shaders             = zone_pos_vert:vertex:main
	                      zone_pattern_frag:fragment:main;

[Image:wavefront]
	size   = $Ignore:values:size $Ignore:values:size;
	format = rg16;

[DescriptorSet:output_wavefront]
	textures = wavefront:allgraphics;

[RenderPass:forward]
	dependencies = compute_positions/compute/rp;
	pipelines    = zones;
	clearcolor   = 0 0 0 0;
	outputs      = wavefront;
	size         = $Ignore:values:size $Ignore:values:size;

[Include:cx_to_radiance] path = modules/compute.rg;
	shaderpath = shaders/cx_to_radiance.comp.spv;
	dependency = forward;

	[RenderPass:cx_to_radiance/rp]
		inherit_swapchain_resolution = false;
		size                         = $Ignore:values:size $Ignore:values:size;

	[DescriptorSet:cx_to_radiance/desc]
		textures      = wavefront:compute;
		storageimages = radiance:compute;

[Image:radiance] 
	format                       = rgba32;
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
	# final_pass = fresnel_zone_plates/rp;
	final_pass = tonemapping/rp;

[Image:imgui/output]
	format = rgba32;
	size   = $Ignore:values:size $Ignore:values:size;
