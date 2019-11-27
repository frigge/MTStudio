[Buffer:wavefront]

[Buffer:normals]

[VertexAttribute:position]

[VertexAttribute:normal]

[Asset:wavefront]
	attributes = position normal;

[Shader:init_wavefront]
	path = shaders/init_wavefront.comp;
[DescriptorSet:init_wavefront]
[Pipeline:init_wavefront]
[RenderPass:init_wavefront]