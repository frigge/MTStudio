[Shader:vert] path = shaders/forward.vert.spv;
[Shader:frag] path = shaders/constant.frag.spv;

[Buffer:vp]
	hostvisible         = true;
	per_swapchain_image = true;

[DescriptorSet:desc]
	ubos           = vp:allgraphics
	                 $scene_geometry/common_state:allgraphics;
	storagebuffers = $scene_geometry/transformations:allgraphics;


[Pipeline:pipeline]
	assets         = $scene_geometry/scene;
	descriptorsets = desc;
	shaders        = vert:vertex:main;

[Image:depth] format = d32;
	size = $size $size;

[Image:_] format = rgba8;
	size = $size $size;

[DescriptorSet:shadow]
	textures = depth:all;
	ubos     = vp:all;

[DescriptorSet:output_depth] textures = depth:allgraphics;

[RenderPass:rp]
	inherit_swapchain_resolution = false;
	size                         = $size $size;
	dependencies                 = $dependency;
	pipelines                    = pipeline;
	depthimage                   = depth;
	clearcolor                   = 0 0 0 0;
	cleardepth                   = 1;
	outputs                      = _;