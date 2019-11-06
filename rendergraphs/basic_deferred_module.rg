[Shader:deferred_vertex]
	path = shaders/deferred.vert.spv;

[Shader:deferred_fragment]
	path = shaders/basic_deferred.frag.spv;

[Module:imageplane]
	path = ../rendergraphs/imageplane_module.rg;

[DescriptorSet:deferred]
	textures = gbuffer_normal;

[Pipeline:deferred]
	assets         = imageplane;
	descriptorsets = deferred;
	shader         = deferred_vertex:vertex:main deferred_fragment:fragment:main;

[RenderPass:deferred]
	pipelines = deferred;
	outputs   = swapchain;
	depth     = false;
