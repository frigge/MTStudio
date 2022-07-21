[Include:scene_geometry] path = modules/geometry.rg;

[Include:rays] path = modules/rt_rays.rg;
[Include:hits] path = modules/rt_hits.rg;

[Image:albedo_textures]   arraysize = 256;
[Image:specular_textures] arraysize = 256;

[Include:ray_generation] path = modules/compute.rg;
	shaderpath = shaders/primary_rays.comp.spv;

	[DescriptorSet:ray_generation/desc]
		ubos          = scene_geometry/vp:compute;
		storageimages = rays/origin:compute
		                rays/direction:compute;

[Include:raytracing] path = modules/raytracing.rg;
	dependency   = ray_generation/rp;
	scene_module = scene_geometry;
	hits         = hits;
	rays         = rays;

[Include:deferred_compute] path = modules/compute.rg;
	shaderpath = shaders/pbr_deferred.comp.spv;
	dependency = gbuffer/gbuffer;
	
	[DescriptorSet:deferred_compute/desc]
		ubos           = scene_geometry/vp:compute
		                 common_state:compute;
		textures       = hits/normal:compute
		                 hits/position:compute
		                 hits/uv:compute
		                 albedo_textures:compute
		                 specular_textures:compute
		                 sky:compute;
		storageimages  = gbuffer/objectidx:compute
		                 raw_image:compute;
		storagebuffers = pbr_materials/albedo:compute
		                 pbr_materials/roughness:compute
		                 texture_indices:compute
		                 lights:compute;

[Include:imgui] path = modules/imgui.rg;
	final_pass = deferred_compute/rp;