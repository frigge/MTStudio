[UniformBuffer:mvp]
	size = 192;

[Module:gbuffer]
	path = ../rendergraphs/basic_gbuffer_module.rg;
	[DescriptorSet:gbuffer] ubo = mvp;

[Module:deferred]
	path = ../rendergraphs/basic_deferred_module.rg;
	[DescriptorSet:deferred] ubo = mvp;

[Image:output]
	format = rgba8;

[RenderPass:deferred]
	outputs = output;

[Module:imgui]
	path = ../rendergraphs/imgui_module.rg;