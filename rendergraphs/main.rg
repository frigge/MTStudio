[Buffer:mvp]
	size = 192;

[Module:renderer]
	# path = ../rendergraphs/rt_gbuffer.rg;
	path = ../rendergraphs/rt_shadows_module.rg;
	# path = ../rendergraphs/rt_primary_visibility_module.rg;

	[Image:output] format = rgba8;
	# [RenderPass:deferred] outputs = output;

[Buffer:settings]
	size = 4;

[VertexAttribute:position]
	format = rgb32;

[VertexAttribute:normal]
	format = rgb32;

[VertexAttribute:uv]
	format = rg32;

[Asset:scene]
	attributes = position normal uv;

[DescriptorSet:settings] ubos = settings:allgraphics;

# [Pipeline:deferred]
# 	descriptorsets = deferred settings;

# [DescriptorSet:output] textures = output:allgraphics;

[Module:imgui]
	path = ../rendergraphs/imgui_module.rg;

[RenderPass:imgui]
	dependencies = rt_gbuffer;