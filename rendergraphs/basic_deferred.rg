[UniformBuffer:mvp]
	size = 192;

[Module:gbuffer]
	path = ../rendergraphs/basic_gbuffer_module.rg;
	[DescriptorSet:gbuffer] ubos = mvp;

[Module:deferred]
	path = ../rendergraphs/basic_deferred_module.rg;
	[DescriptorSet:deferred] ubos = mvp;

[Image:output]
	format = rgba8;

[RenderPass:deferred]
	outputs = output;

# [DescriptorSet:gbuffer_albedo_vis]
# 	textures = gbuffer_albedo;

[DescriptorSet:deferred_output_vis]
	textures = output;
	
# [DescriptorSet:gbuffer_normal_vis]
# [DescriptorSet:gbuffer_uv_vis]

[Module:imgui]
	path = ../rendergraphs/imgui_module.rg;