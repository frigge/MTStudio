[Buffer:wavefront]
[Buffer:normals]
[Buffer:colors]
[Buffer:indices]

[VertexAttribute:position]
	buffer = wavefront;
	format = rgb32;

[VertexAttribute:normal]
	buffer = normals;
	format = rgb32;

[VertexAttribute:colors]
	buffer = colors;
	format = rgb32;

[Asset:wavefront]
	attributes   = position normal colors;
	index_buffer = indices;

[Shader:init]
	path = shaders/init_wavefront.comp.spv;

[Shader:step]
	path = shaders/step_wavefront.comp.spv;

[DescriptorSet:init]
	storagebuffers = wavefront:compute
	                 normals:compute
					 colors:compute
					 indices:compute;

[Pipeline:init]
	type           = compute;
	shaders        = init:compute:main;
	descriptorsets = init;

[RenderPass:init]
	pipelines = init;

[DescriptorSet:step]
	storagebuffers = wavefront:compute
	                 normals:compute
					 colors:compute;

[Pipeline:vis]
	assets = wavefront;

[Pipeline:step]
	type           = compute;
	shaders        = step:compute:main;
	descriptorsets = step;

[RenderPass:step]
	pipelines = step;