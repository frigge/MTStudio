[Buffer:viewports] hostvisible = true;
# Parameterizes viewport_generation
[Buffer:viewport_setup] hostvisible = true;

[Shader:vert] path = shaders/multi_viewport_gbuffer.vert.spv;
[Shader:frag] path = shaders/multi_viewport_gbuffer.frag.spv;
[Shader:geom] path = shaders/multi_viewport_gbuffer.geom.spv;

[Image:normal]    format = rgba16;
[Image:tangent]   format = rgba16;
[Image:position]  format = rgba16;
[Image:uv]        format = rgba16;
[Image:objectidx]
	transfer_source = true;
	format          = r16u;

# Debugging outputs
[DescriptorSet:output_normal]   textures = normal:allgraphics;
[DescriptorSet:output_tangent]  textures = tangent:allgraphics;
[DescriptorSet:output_position] textures = position:allgraphics;
[DescriptorSet:output_uv]       textures = uv:allgraphics;

[DescriptorSet:desc]

[DescriptorSet:gbuffer]
	textures = position:all
	           normal:all
			   tangent:all
			   uv:all;

	storageimages = objectidx:all;


# Generates a set of viewports from the one in common_state
[Module:viewport_generation] path = modules/compute.rg;
    #shaderpath = shaders/viewport_generation.comp.spv;
    shaderpath = $shaderpath;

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

[RenderPass:gbuffer]
	dependencies = viewport_generation/rp;
	pipelines    = pipeline;
	depth        = true;
	clearcolor   = 0 0 0 0;
	cleardepth   = 1;
	outputs      = position normal tangent uv objectidx $rays/origin $rays/direction;
