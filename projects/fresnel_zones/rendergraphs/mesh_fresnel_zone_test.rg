[Buffer:zone_positions] hostvisible = true;
[Buffer:zone_indices]   hostvisible = true;

[VertexAttribute:zone_positions]
	buffer = zone_positions;
	format = rg32;

[Asset:zones]
	index_buffer = zone_indices;
	attributes   = zone_positions;

[Buffer:parameters]
	hostvisible         = true;
	per_swapchain_image = true;

[Buffer:zone_plates] hostvisible = true;

[DescriptorSet:zone_desc]
	ubos           = parameters:allgraphics;
	storagebuffers = zone_plates:allgraphics;
	textures       = lookup_table:fragment;

[Image:lookup_table]
	size = 1024 1024;
	format = rg32;

[DescriptorSet:output_lookup_table]
	textures = lookup_table:allgraphics;

[Include:lookup_table] path = modules/compute.rg;
	shaderpath = shaders/fresnel_zone_plates.comp.spv;

	[RenderPass:lookup_table/rp]
		size = 1024 1024;

	[DescriptorSet:lookup_table/desc]
		ubos          = parameters:compute;
		storageimages = lookup_table:compute;

[Shader:zone_pos_vert]
	path = shaders/zone_pos.vert.spv;

[Shader:zone_pattern_frag]
	path = shaders/zone_pattern.frag.spv;

[Pipeline:zones]
	type                = graphics;
	assets              = zones;
	color_blend_factors = one one;
	descriptorsets      = zone_desc;
	shaders             = zone_pos_vert:vertex:main
	                      zone_pattern_frag:fragment:main;

[Image:wavefront]
	size   = 1024 1024;
	format = rg32;

[DescriptorSet:output_wavefront]
	textures = wavefront:allgraphics;

[RenderPass:forward]
	# dependencies = lookup_table/rp;
	pipelines    = zones;
	clearcolor   = 0 0 0 0;
	outputs      = wavefront;
	size         = 1024 1024;

[Include:fresnel_zone_plates] path = modules/compute.rg;
	shaderpath = shaders/fresnel_zone_plates.comp.spv;

	[RenderPass:fresnel_zone_plates/rp]
		size = 1024 1024;

	[DescriptorSet:fresnel_zone_plates/desc]
		ubos          = parameters:compute;
		storageimages = imgui/output:compute;

######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	# final_pass = fresnel_zone_plates/rp;
	final_pass = forward;

[Image:imgui/output]
	format = rgba32;
	size   = 1024 1024;
