[Shader:vert]
	path = shaders/gbuffer.vert.spv;

[Shader:frag]
	path = shaders/gbuffer.frag.spv;

[Pipeline:pipeline]
	shaders = vert:vertex:main
	          frag:fragment:main;