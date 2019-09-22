[Shader:deferred]
	vertex   = shaders/deferred.vert.spv;
	fragment = shaders/deferred.frag.spv;

[Module:imageplane]
	path = ../rendergraphs/imageplane_module.rg;

[DescriptorSet:deferred]
	textures = gbuffer_normal gbuffer_albedo gbuffer_specular;

[Pipeline:deferred]
	assets         = imageplane;
	descriptorsets = deferred;
	shader         = deferred;

[RenderPass:deferred]
	pipelines = deferred;
	outputs   = swapchain;
	depth     = false;
