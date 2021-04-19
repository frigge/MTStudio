[Shader:vert]
	path = shaders/imgui.vert.spv;

[Shader:frag]
	path = shaders/imgui.frag.spv;

[Buffer:vertex_buffer]
[Buffer:index_buffer]
# [Buffer:indirect_buffer]

[VertexAttribute:vertex_attribute]
	buffer = vertex_buffer;
	format = rg32 rg32 rgba8;

[Asset:asset]
	attributes      = vertex_attribute;
	index_buffer    = index_buffer;
	# indirect_buffer = indirect_buffer;
	indextype       = uint16;

[Image:fonts]
	format               = rgba8;
	transfer_destination = true;

[DescriptorSet:imgui]
	textures = fonts:allgraphics;

[Pipeline:imgui]
	assets              = asset;
	shaders             = vert:vertex:main frag:fragment:main;
	descriptorsets      = imgui;
	pushconstants       = 16:allgraphics; #(vec2, vec2) => 4 * sizeof(float) = 4 * 4
	color_blend_factors = src_alpha one_minus_src_alpha;
	alpha_blend_factors = one_minus_src_alpha zero;

[RenderPass:imgui]
    dependencies = $final_pass;
	pipelines    = imgui;
	clearcolor   = 0 0 0 0;
	depth        = false;
	outputs      = swapchain;

[Image:output]
	format                       = rgba8;
	inherit_swapchain_resolution = true;
	transfer_source              = true;

[DescriptorSet:output] textures = output:allgraphics;