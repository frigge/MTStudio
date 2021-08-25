[Shader:vert] path = shaders/gbuffer.vert.spv;
[Shader:frag] path = shaders/gbuffer.frag.spv;

[DescriptorSet:desc]

[Pipeline:pipeline]
	assets         = $asset;
	descriptorsets = desc;
	shaders        = vert:vertex:main
	                 frag:fragment:main;

[RenderPass:gbuffer]
	pipelines  = pipeline;
	depthimage = $hits/depth;
	clearcolor = 0 0 0 0;
	cleardepth = 1;
	outputs    = $hits/position
	             $hits/normal
	             $hits/tangent
	             $hits/uv
	             $hits/objectidx;