[Include:scene_geometry] path = modules/geometry.rg;

[Image:raw_image]
	format                       = rgba32;
	inherit_swapchain_resolution = true;
[Image:accumulation]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[Include:hits] path = modules/hits.rg;
[Include:pbr_materials] path = modules/materials.rg;

[Buffer:viewports]      hostvisible = true;
[Buffer:viewport_setup] hostvisible = true;
[Include:viewport_generation] path = modules/compute.rg;
	shaderpath = shaders/viewport_generation.comp.spv;

	[Pipeline:viewport_generation/pipe]
		descriptorsets = scene_geometry/common_state
		                 viewport_generation/desc;

	[DescriptorSet:viewport_generation/desc]
		storagebuffers = viewports:compute
		                 viewport_setup:compute;

[Shader:geom] path = shaders/multi_viewport_gbuffer.geom.spv;
[Include:gbuffer] path = modules/gbuffer.rg;
	asset = scene_geometry/scene;
	hits  = hits;

	[Shader:gbuffer/vert] path = shaders/multi_viewport_gbuffer.vert.spv;

	[Pipeline:gbuffer/pipeline]
	    descriptorsets = scene_geometry/common_state
		                 pbr_materials/materials
						 gbuffer/desc;
		shaders =        gbuffer/vert:vertex:main
		                 geom:geometry:main
				         gbuffer/frag:fragment:main;
		pushconstants =  4:allgraphics;

	[DescriptorSet:gbuffer/desc]
		storagebuffers = scene_geometry/transformations:allgraphics
						viewports:allgraphics;

	[RenderPass:gbuffer/gbuffer]
		dependencies = viewport_generation/rp;

[Buffer:lights] hostvisible = true;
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
