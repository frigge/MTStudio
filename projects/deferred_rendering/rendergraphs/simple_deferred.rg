[Include:scene_geometry] path = modules/geometry.rg;

[Include:hits] path = modules/hits.rg;
[Include:gbuffer] path = modules/gbuffer.rg;
	asset = scene_geometry/scene;
	hits  = hits;

	[Shader:gbuffer/vert] path = shaders/gbuffer_jittered.vert.spv;

	[Pipeline:gbuffer/pipeline]
	    descriptorsets = scene_geometry/common_state
		                 pbr_materials/materials
						 gbuffer/desc;

	[DescriptorSet:gbuffer/desc]
		storagebuffers = scene_geometry/transformations:allgraphics;

[Include:pbr_materials] path = modules/materials.rg;

[Buffer:lights] hostvisible = true;
[Image:raw_image]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[Image:accumulation]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[Include:shadow] path = modules/shadow_pass.rg;
	scene_geometry = scene_geometry;
	size           = 1024;

	[Shader:shadow/vert] path = shaders/forward_jittered.vert.spv;

[Include:sky] path = modules/sky.rg;
	dependency     = gbuffer/gbuffer;
	scene_geometry = scene_geometry;
	materials      = pbr_materials;
	gbuffer        = hits/desc_read_only;

	[Shader:sky/sky/shader]
		path = shaders/sky.comp.spv;

[Include:deferred_compute] path = modules/compute.rg;
	shaderpath = shaders/pbr_deferred_shadows.comp.spv;
	dependency = shadow/rp gbuffer/gbuffer sky/sky/rp;

	[Pipeline:deferred_compute/pipe]
	    descriptorsets = scene_geometry/common_state
		                 pbr_materials/materials
						 hits/desc_read_only
						 deferred_compute/desc
						 shadow/shadow;
	
	[DescriptorSet:deferred_compute/desc]
		storageimages  = raw_image:compute;
		storagebuffers = lights:compute;

[Image:radiance]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[Include:add_sky] path = modules/compute.rg;
	shaderpath = shaders/add.comp.spv;
	dependency = deferred_compute/rp;

	[DescriptorSet:add_sky/desc]
		textures      = sky/sky_out:compute raw_image:compute;
		storageimages = radiance:compute;

[Include:accumulation] path = modules/xma.rg;
	dependency = add_sky/rp;

	[DescriptorSet:accumulation/compute/desc]
		ubos          = scene_geometry/common_state:compute;
		storageimages = radiance:compute accumulation:compute;

[Include:tonemapping] path = modules/tonemapping.rg;
	dependency = accumulation/compute/rp;

	[DescriptorSet:tonemapping/compute/desc]
		textures      = accumulation:compute;
		storageimages = imgui/output:compute;

[Include:overlay] path = modules/compute.rg;
	shaderpath = shaders/overlay.comp.spv;
	dependency = tonemapping/compute/rp;

	[DescriptorSet:overlay/desc]
		ubos          = scene_geometry/vp:compute scene_geometry/common_state:compute;
		textures      = hits/position:compute hits/normal:compute;
		storageimages = imgui/output:compute hits/objectidx:compute;

[Include:imgui] path = ../rendergraphs/modules/imgui.rg;
	final_pass = overlay/rp;
