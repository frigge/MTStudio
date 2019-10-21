[Module:renderer]
	path = ../rendergraphs/basic_forward.rg;

	[Image:output] format = rgba8;
	[RenderPass:forward] outputs = output;

[Buffer:settings]
	size = 4;

[DescriptorSet:settings] ubos = settings;

[Pipeline:forward]
	descriptorsets = forward settings;

[DescriptorSet:output] textures = output;

[Module:imgui]
	path = ../rendergraphs/imgui_module.rg;

[RenderPass:imgui]
	dependencies = forward;