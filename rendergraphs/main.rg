[Module:renderer]
	# path = ../rendergraphs/rt_gbuffer.rg;
	path = ../rendergraphs/rt_shadows_module.rg;

	[Image:output] format = rgba8;
	[RenderPass:deferred] outputs = output;

[Buffer:settings]
	size = 4;

[DescriptorSet:settings] ubos = settings:allgraphics;

[Pipeline:deferred]
	descriptorsets = deferred settings;

[DescriptorSet:output] textures = output:allgraphics;

[Module:imgui]
	path = ../rendergraphs/imgui_module.rg;

[RenderPass:imgui]
	dependencies = deferred;