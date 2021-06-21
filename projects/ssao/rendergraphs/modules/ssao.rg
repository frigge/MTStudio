# Parameters:
# $output_image     - output target
# $gbuffer          - location of the depth image.
# $geometry         - location of the scene_geometry module.
# $dependency       - RP dependencies.

[DescriptorSet:output]
    textures = $output_image:allgraphics;

[Shader:shader]
	path = shaders/ssao.comp.spv;

[Buffer:settings]
    hostvisible = true;

[DescriptorSet:desc]
    storageimages  = $output_image:compute
                     $gbuffer/depth:compute;
    ubos           = settings:compute;
    storageimages  = $raw_image:compute;

[Pipeline:pipe]
	type           = compute;
	descriptorsets = $geometry/common_state
                     $gbuffer/gbuffer
                     desc;
	shaders        = shader:compute:main;

[RenderPass:rp]
	pipelines    = pipe;
	dependencies = $dependency;