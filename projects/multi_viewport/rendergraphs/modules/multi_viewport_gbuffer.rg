[Buffer:viewports] hostvisible = true;
# Parameterizes viewport_generation
[Buffer:viewport_setup] hostvisible = true;

[Shader:vert] path = shaders/multi_viewport_gbuffer.vert.spv;
[Shader:frag] path = shaders/multi_viewport_gbuffer.frag.spv;
[Shader:geom] path = shaders/multi_viewport_gbuffer.geom.spv;

[DescriptorSet:desc]

# Generates a set of viewports from the one in common_state
[Include:viewport_generation] path = modules/compute.rg;
	shaderpath = shaders/viewport_generation.comp.spv;

	[Pipeline:viewport_generation/pipe]
		descriptorsets = scene_geometry/common_state viewport_generation/desc;

	[DescriptorSet:viewport_generation/desc]
		storagebuffers = viewports:compute
		                 viewport_setup:compute;

[Pipeline:pipeline]
	assets         = $asset;
	descriptorsets = desc;
	shaders        = vert:vertex:main
	                 frag:fragment:main
	                 geom:geometry:main;
	pushconstants  = 4:allgraphics;

[Image:depth] format = d32;

[RenderPass:gbuffer]
	dependencies = viewport_generation/rp;
	pipelines    = pipeline;
	depthimage   = $hits/depth;
	clearcolor   = 0 0 0 0;
	cleardepth   = 1;
	outputs      = $hits/position
	               $hits/normal
	               $hits/tangent
	               $hits/uv
	               $hits/objectidx
	               $rays/origin
	               $rays/direction;