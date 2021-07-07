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

[Include:sky] path = modules/sky.rg;
	dependency     = gbuffer/gbuffer;
	scene_geometry = scene_geometry;
	materials      = pbr_materials;
	gbuffer        = hits/desc_read_only;

	[Shader:sky/sky/shader]
		path = shaders/sky.comp.spv;

[Include:rays] path = modules/rt_rays.rg;
[Include:reflection_rays] path = modules/compute.rg;
	shaderpath = shaders/reflection_rays.comp.spv;
	dependency = sky/sky/rp;

	[Pipeline:reflection_rays/pipe]
		descriptorsets = scene_geometry/common_state
		                 hits/desc_read_only
						 rays/desc;
		
[Include:reflection_hits] path = modules/hits.rg;

[Include:raymarching] path = modules/raymarching_closesthit.rg;
    gbuffer         = hits/desc_read_only;
    dependency      = reflection_rays/rp;
    geometry        = scene_geometry;
	color           = sky/sky_out;
	hits            = reflection_hits/desc_rw;
	rays            = rays/desc_read_only;

[Image:reflection]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[Include:compute_reflection] path = modules/compute.rg;
	shaderpath = shaders/compute_reflection.comp.spv;

	[DescriptorSet:compute_reflection/desc]
		storageimages = reflection:compute;

	[Pipeline:compute_reflection/pipe]
		descriptorsets = reflection_hits/desc_read_only
		                 compute_reflection/desc;

[Image:radiance]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[Include:add_ssr] path = modules/compute.rg;
	shaderpath = shaders/add.comp.spv;
	dependency = raymarching/comp/rp;

	[DescriptorSet:add_ssr/desc]
		textures      = reflection:compute sky/sky_out:compute;
		storageimages = radiance:compute;

########################################### output
[Image:accumulation]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[Include:accumulation] path = modules/xma.rg;
	dependency = add_ssr/rp;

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
