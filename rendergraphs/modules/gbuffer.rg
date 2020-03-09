[Shader:vert]
	path = shaders/gbuffer.vert.spv;

[Shader:frag]
	path = shaders/gbuffer.frag.spv;

[Image:normal]
	format = rgba16;

[Image:position]
	format = rgba16;

[Image:objectidx]
	format                       = r16u;
	inherit_swapchain_resolution = true;

[DescriptorSet:desc]
	storageimages = objectidx:allgraphics;

[Pipeline:pipeline]
	descriptorsets = desc;
	shaders        = vert:vertex:main
	                 frag:fragment:main;

[RenderPass:gbuffer]
	pipelines  = pipeline;
	depth      = true;
	clearcolor = 0 0 0 0;
	cleardepth = 1;
	outputs    = position normal;

#debugging outputs
[DescriptorSet:output_normal]
	textures = normal:allgraphics;

[DescriptorSet:output_position]
	textures = position:allgraphics;