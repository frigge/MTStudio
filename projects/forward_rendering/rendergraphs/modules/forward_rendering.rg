[Shader:vert] path = shaders/forward.vert.spv;
[Shader:frag] path = shaders/forward.frag.spv;

[DescriptorSet:desc]
	ubos           = $scene_geometry/vp:allgraphics
	                 $scene_geometry/common_state:allgraphics;
	storagebuffers = $scene_geometry/transformations:allgraphics
	                 $lights:allgraphics;

[Pipeline:pipeline]
	assets         = $scene_geometry/scene;
	descriptorsets = desc;
	shaders        = vert:vertex:main
	                 frag:fragment:main;

[Image:depth] format = d32;
[DescriptorSet:output_depth] textures = depth:allgraphics;

[RenderPass:rp]
	dependencies = $dependency;
	pipelines    = pipeline;
	depthimage   = depth;
	clearcolor   = 0 0 0 0;
	cleardepth   = 1;
	outputs      = $outputs;