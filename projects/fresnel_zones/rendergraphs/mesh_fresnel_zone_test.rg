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

[DescriptorSet:zone_desc]
	ubos = parameters:allgraphics;

[Shader:zone_pos_vert]
	path = shaders/zone_pos.vert.spv;

[Shader:zone_pattern_frag]
	path = shaders/zone_pattern.frag.spv;

[Pipeline:zones]
	type           = graphics;
	assets         = zones;
	descriptorsets = zone_desc;
	shaders        = zone_pos_vert:vertex:main
	                 zone_pattern_frag:fragment:main;

[Image:wavefront]
	size   = 1024 1024;
	format = rg32;

[RenderPass:forward]
	pipelines  = zones;
	clearcolor = 0 0 0 0;
	outputs    = imgui/output;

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
