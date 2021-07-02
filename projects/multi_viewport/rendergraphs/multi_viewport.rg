[Include:scene_geometry] path = modules/geometry.rg;

[Image:raw_image]
	format                       = rgba32;
	inherit_swapchain_resolution = true;
[Image:accumulation]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[Include:rays] path = modules/rt_rays.rg;

[Include:hits] path = modules/hits.rg;
[Include:gbuffer] path = modules/multi_viewport_gbuffer.rg;
    asset = scene_geometry/scene;
	rays  = rays;
	hits  = hits;

    [Pipeline:gbuffer/pipeline]
        descriptorsets = scene_geometry/common_state gbuffer/desc;

    [DescriptorSet:gbuffer/desc]
        storagebuffers = gbuffer/viewports:allgraphics
      	                 scene_geometry/transformations:allgraphics;

[Buffer:lights] hostvisible = true;
[Include:pbr_materials] path = modules/materials.rg;

[Include:deferred_compute] path = modules/compute.rg;
	shaderpath = shaders/pbr_deferred.comp.spv;
	dependency = gbuffer/gbuffer;

	[Pipeline:deferred_compute/pipe]
	    descriptorsets = scene_geometry/common_state
		                 pbr_materials/materials
		                 hits/desc_read_only
						 deferred_compute/desc;

	[DescriptorSet:deferred_compute/desc]
		storageimages  = raw_image:compute;
		storagebuffers = lights:compute;

	[DescriptorSet:deferred_compute/desc]
		storageimages  = raw_image:compute;
		storagebuffers = lights:compute;

[Include:accumulation] path = modules/xma.rg;
	dependency = deferred_compute/rp;

	[DescriptorSet:accumulation/compute/desc]
		ubos          = scene_geometry/common_state:compute;
		storageimages = raw_image:compute accumulation:compute;

[Include:tonemapping] path = modules/tonemapping.rg;
	dependency = accumulation/compute/rp;

	[DescriptorSet:tonemapping/compute/desc]
		textures      = accumulation:compute;
		storageimages = imgui/output:compute;

#TODO give the whole gbuffer to the overlay module maybe ?
[Include:overlay] path = modules/compute.rg;
	shaderpath = shaders/overlay.comp.spv;
	dependency = tonemapping/compute/rp;

	[DescriptorSet:overlay/desc]
		ubos          = scene_geometry/vp:compute scene_geometry/common_state:compute;
		textures      = hits/position:compute hits/normal:compute;
		storageimages = imgui/output:compute hits/objectidx:compute;


######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	final_pass = overlay/rp;
