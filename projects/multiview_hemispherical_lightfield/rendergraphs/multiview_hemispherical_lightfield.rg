[Include:scene_geometry] path = modules/geometry.rg;

[Image:raw_image] format = rgba32;

[Image:accumulation] format = rgba32;

[Include:rays] path = modules/rt_rays.rg;

[Include:gbuffer] path = modules/multi_viewport_gbuffer.rg;
    asset = scene_geometry/scene;
	rays  = rays;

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
		                 gbuffer/gbuffer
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

[Image:lf_output]
	format = rgba8;

[DescriptorSet:output_lf]
	textures = lf_output:allgraphics;

[Include:to_lightfield] path = modules/compute.rg;
	shaderpath = shaders/to_lightfield.comp.spv;
	dependency = tonemapping/compute/rp;

	[Pipeline:to_lightfield/pipe]
		descriptorsets = to_lightfield/desc gbuffer/gbuffer;

	[DescriptorSet:to_lightfield/desc]
		textures       = imgui/output:compute;
		storageimages  = lf_output:compute;
		storagebuffers = gbuffer/viewports:compute;

[Include:overlay] path = modules/compute.rg;
	shaderpath = shaders/overlay.comp.spv;
	# dependency = tonemapping/compute/rp;
	dependency = to_lightfield/rp;

	[DescriptorSet:overlay/desc]
		ubos          = scene_geometry/vp:compute scene_geometry/common_state:compute;
		textures      = gbuffer/position:compute gbuffer/normal:compute;
		storageimages = imgui/output:compute gbuffer/objectidx:compute;


######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	final_pass = overlay/rp;

	[Image:imgui/output]
		inherit_swapchain_resolution = false;