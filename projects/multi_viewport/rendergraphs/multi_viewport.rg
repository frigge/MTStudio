[Module:scene_geometry] path = modules/geometry.rg;

[Buffer:viewports] hostvisible = true;

# Generates a set of viewports from the one in common_state
[Module:viewport_generation] path = modules/compute.rg;
    shaderpath = shaders/viewport_generation.comp.spv;

	[Pipeline:viewport_generation/pipe]
	    descriptorsets = scene_geometry/common_state viewport_generation/desc;

    [DescriptorSet:viewport_generation/desc]
      	storagebuffers = viewports:compute;

#
[Module:gbuffer] path = modules/multi_viewport_gbuffer.rg;
    asset = scene_geometry/scene;

    [Pipeline:gbuffer/pipeline]
        descriptorsets = scene_geometry/common_state gbuffer/desc;
		pushconstants = 4:allgraphics;

    [DescriptorSet:gbuffer/desc]
        storagebuffers = viewports:allgraphics;
      	storagebuffers = scene_geometry/transformations:allgraphics;

    [RenderPass:gbuffer/gbuffer]
        dependencies = viewport_generation/rp;

[Module:deferred_compute] path = modules/compute.rg;
	shaderpath = shaders/multiview_deferred.comp.spv;
	dependency = gbuffer/gbuffer;

	[Pipeline:deferred_compute/pipe]
	    descriptorsets = scene_geometry/common_state deferred_compute/desc;

	[DescriptorSet:deferred_compute/desc]
		textures       = gbuffer/normal:compute
		                 gbuffer/position:compute
		                 gbuffer/uv:compute;
		storageimages  = gbuffer/objectidx:compute imgui/output:compute;
        storagebuffers = viewports:allgraphics;


######## Imgui output
## Buffers for the GUI itself
[Module:imgui] path = modules/imgui.rg;
	final_pass = deferred_compute/rp;
