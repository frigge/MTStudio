[Shader:imgui_vert]
	path = shaders/imgui.vert.spv;

[Shader:imgui_frag]
	path = shaders/imgui.frag.spv;

[Buffer:imgui_vertex_buffer]
[Buffer:imgui_index_buffer]

[VertexAttribute:imgui_vertex_attribute]
	buffer = imgui_vertex_buffer;
	format = rg32 rg32 rgba8;

[Asset:imgui_asset]
	attributes   = imgui_vertex_attribute;
	index_buffer = imgui_index_buffer;
	indextype    = uint16;

[Image:imgui_fonts]
	format               = rgba8;
	transfer_destination = true;

[DescriptorSet:imgui]
	textures = imgui_fonts;

[Pipeline:imgui]
	assets              = imgui_asset;
	shaders             = imgui_vert:vertex:main imgui_frag:fragment:main;
	descriptorsets      = imgui;
	pushconstants       = 16; #(vec2, vec2) => 4 * sizeof(float) = 4 * 4
	color_blend_factors = src_alpha one_minus_src_alpha;
	alpha_blend_factors = one_minus_src_alpha zero;

[RenderPass:imgui]
	pipelines  = imgui;
	clearcolor = 0 0 0 0;
	depth      = false;
	outputs    = swapchain;

[Image:output]
	format                       = rgba8;
	inherit_swapchain_resolution = true;
	per_swapchain_image          = true;

[DescriptorSet:output] textures = output:allgraphics;
