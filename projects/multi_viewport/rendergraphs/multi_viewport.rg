[Module:scene_geometry] path = modules/geometry.rg;

[Buffer:viewports] hostvisible      = true;

[Image:raw_image]
	format                       = rgba32;
	inherit_swapchain_resolution = true;
[Image:accumulation]
	format                       = rgba32;
	inherit_swapchain_resolution = true;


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

    [RenderPass:gbuffer/gbuffer]
        dependencies = viewport_generation/rp;

    [Pipeline:gbuffer/pipeline]
        descriptorsets = scene_geometry/common_state gbuffer/desc;

    [DescriptorSet:gbuffer/desc]
        storagebuffers = viewports:allgraphics
      	                 scene_geometry/transformations:allgraphics;

[Module:deferred_compute] path = modules/compute.rg;
	shaderpath = shaders/multiview_deferred.comp.spv;
	dependency = gbuffer/gbuffer;

	[Pipeline:deferred_compute/pipe]
	    descriptorsets = scene_geometry/common_state deferred_compute/desc;

	[DescriptorSet:deferred_compute/desc]
		textures       = gbuffer/normal:compute
		                 gbuffer/position:compute
		                 gbuffer/uv:compute;
		storageimages  = gbuffer/objectidx:compute raw_image:compute;

        storagebuffers = viewports:compute;


[Module:accumulation] path = modules/xma.rg;
	dependency = deferred_compute/rp;

	[DescriptorSet:accumulation/compute/desc]
		ubos          = scene_geometry/common_state:compute;
		storageimages = raw_image:compute accumulation:compute;

[Module:tonemapping] path = modules/tonemapping.rg;
	dependency = accumulation/compute/rp;

	[DescriptorSet:tonemapping/compute/desc]
		textures      = accumulation:compute;
		storageimages = imgui/output:compute;

[Module:overlay] path = modules/compute.rg;
	shaderpath = shaders/overlay.comp.spv;
	dependency = tonemapping/compute/rp;

	[DescriptorSet:overlay/desc]
		ubos          = scene_geometry/vp:compute scene_geometry/common_state:compute;
		textures      = gbuffer/position:compute gbuffer/normal:compute;
		storageimages = imgui/output:compute gbuffer/objectidx:compute;


######## Imgui output
## Buffers for the GUI itself
[Module:imgui] path = modules/imgui.rg;
	final_pass = overlay/rp;
