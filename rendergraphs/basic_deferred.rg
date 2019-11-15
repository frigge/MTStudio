[Buffer:mvp]
	size = 192;

[Image:gbuffer_albedo]
	format = rgba16;

[Image:gbuffer_specular]
	format = rgba16;

[Module:gbuffer]
	path = ../rendergraphs/basic_gbuffer_module.rg;

	[DescriptorSet:gbuffer]
		ubos = mvp:allgraphics;

	[RenderPass:gbuffer]
		outputs = gbuffer_normal gbuffer_albedo gbuffer_specular;

	[Shader:gbuffer]
		vertex   = shaders/gbuffer_pbr_textures.vert.spv;
		fragment = shaders/gbuffer_pbr_textures.frag.spv;


[Module:deferred]
	path = ../rendergraphs/basic_deferred_module.rg;
	[DescriptorSet:deferred]
		ubos     = mvp:allgraphics;
		textures = gbuffer_albedo gbuffer_specular;

[Module:imgui]
	path = ../rendergraphs/imgui_module.rg;

[RenderPass:imgui]
	dependencies = deferred;

[RenderPass:deferred]
	outputs = output;

[DescriptorSet:deferred_output_vis]
	textures = output:allgraphics;
