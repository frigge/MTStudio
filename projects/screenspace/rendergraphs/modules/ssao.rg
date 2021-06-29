# Parameters:
# $gbuffer          - location of the depth image.
# $geometry         - location of the scene_geometry module.
# $dependency       - RP dependencies.

[Image:img]
	format                       = r32;
	inherit_swapchain_resolution = true;

[DescriptorSet:output]
    textures = img:allgraphics;

[Shader:shader]
	path = shaders/ssao.comp.spv;

[Buffer:settings]
    hostvisible = true;

[DescriptorSet:desc]
    storageimages = img:compute;
	textures      = $gbuffer/depth:compute;
    ubos          = settings:compute;

[Pipeline:pipe]
	type           = compute;
	descriptorsets = $geometry/common_state
                     $gbuffer/gbuffer
                     desc;
	shaders        = shader:compute:main;

[RenderPass:rp]
	pipelines    = pipe;
	dependencies = $dependency;