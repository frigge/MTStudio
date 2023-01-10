[Shader:vert] path = shaders/multi_viewport_gbuffer.vert.spv;
[Shader:frag] path = shaders/gbuffer.frag.spv;
[Shader:geom] path = shaders/multi_viewport_gbuffer.geom.spv;

[DescriptorSet:desc]

[Pipeline:pipeline]
	assets         = $asset;
	descriptorsets = desc;
	shaders        = vert:vertex:main
	                 frag:fragment:main
	                 geom:geometry:main;
	pushconstants  = 4:allgraphics;

[RenderPass:gbuffer]
	pipelines    = pipeline;
	depthimage   = $hits/depth;
	clearcolor   = 0 0 0 0;
	cleardepth   = 1;
	outputs      = $hits/position
	               $hits/normal
	               $hits/tangent
	               $hits/uv
	               $hits/objectidx;
