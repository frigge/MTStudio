[Include:scene_geometry] path = modules/geometry.rg;

[Include:hits] path = modules/hits.rg;
	depth_format = d32; 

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
	depth_format = r32;

[Include:hits_rw] path = modules/hits_writable.rg; 
	hits = reflection_hits;

[Buffer:raymarching_settings]
	hostvisible = true;

[Include:raymarching] path = modules/raymarching_closesthit.rg;
    dependency      = reflection_rays/rp;
    gbuffer         = hits/desc_read_only;
    geometry        = scene_geometry;
	rays            = rays/desc_read_only;
	hits            = hits_rw/;

[Image:reflection]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[DescriptorSet:output_reflection] textures = reflection:allgraphics;

[Include:compute_reflection] path = modules/compute.rg;
	shaderpath = shaders/compute_reflection.comp.spv;
	dependency = raymarching/comp/rp;

	[DescriptorSet:compute_reflection/desc]
		textures      = sky/sky_out:compute;
		storageimages = reflection:compute;

	[Pipeline:compute_reflection/pipe]
		descriptorsets = scene_geometry/common_state
		                 compute_reflection/desc
		                 reflection_hits/desc_read_only;

[Image:radiance]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[Include:add_ssr] path = modules/compute.rg;
	shaderpath = shaders/add.comp.spv;
	dependency = compute_reflection/rp;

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
