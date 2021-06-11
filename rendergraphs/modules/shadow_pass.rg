[Shader:vert] path = shaders/forward.vert.spv;

[Buffer:vp] size = 128;

[DescriptorSet:desc]
	ubos           = vp:allgraphics
	                 $scene_geometry/common_state:allgraphics;
	storagebuffers = $scene_geometry/transformations:allgraphics;

[Pipeline:pipeline]
	assets         = $scene_geometry/scene;
	descriptorsets = desc;
	shaders        = vert:vertex:main;

[Image:depth] format = d32;
	size = $size;
	layers = 6;

[RenderPass:rp]
	inherit_swapchain_resolution = false;
	size                         = $size;
	dependencies                 = $dependency;
	pipelines                    = pipeline;
	depthimage                   = depth;
	clearcolor                   = 0 0 0 0;
	cleardepth                   = 1;