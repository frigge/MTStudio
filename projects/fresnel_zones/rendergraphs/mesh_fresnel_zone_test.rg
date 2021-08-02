[Buffer:zone_positions] hostvisible = true;
[Buffer:zone_indices] hostvisible = true;

[VertexAttribute:zone_positions]
	buffer = zone_positions;
	format = rg32;

[Asset:zones]
	index_buffer = zone_indices;

[Buffer:parameters]
	hostvisible         = true;
	per_swapchain_image = true;

[Pipeline:zones]
	type           = graphics;
	assets         = voxel_pos;
	descriptorsets = voxel_desc;
	shaders        = voxel_pos_vert:vertex:main
	                 constant_frag:fragment:main;

[Image:wavefront]
	size 1024 1024;
	format = rg32;

[RenderPass:forward]
	pipelines  = pipeline;
	depthimage = depth;
	clearcolor = 0 0 0 0;
	cleardepth = 1;
	outputs    = wavefront;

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
	final_pass = fresnel_zone_plates/rp;

[Image:imgui/output]
	format = rgba32;
	size   = 1024 1024;
