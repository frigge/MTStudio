[Module:shadow_rays] path = modules/compute.rg;
	shaderpath = shaders/shadow_rays.comp.spv;
	dependency = $dependency;

	[DescriptorSet:shadow_rays/desc]
		storageimages = lighting_color:compute;
		storagebuffers = lights:compute;

	[Pipeline:shadow_rays/pipe]
		descriptorsets = shadow_rays/desc
		                 rt_hits/desc
		                 rt_rays/desc
		                 sd_rays/desc
		                 scene_geometry/common_state
		                 $materials/materials;


[Module:shadow_trace] path = modules/shadow.rg;
	dependency   = shadow_rays/rp;
	scene_module = scene_geometry;
	accel        = $accel;
	hits         = sd_hits;
	rays         = sd_rays;

[Module:lighting] path = modules/compute.rg;
	shaderpath = shaders/lighting.comp.spv;
	dependency = shadow_trace/rp;

	[DescriptorSet:lighting/desc]
	storageimages = throughput:compute
	                accumulation:compute
	                lighting_color:compute;

	[Pipeline:lighting/pipe]
		descriptorsets = lighting/desc
		                 sd_hits/desc;


[Module:extension_rays] path = modules/compute.rg;
	shaderpath = shaders/extension_rays.comp.spv;
	dependency = lighting/rp;

	[DescriptorSet:extension_rays/desc]
		storageimages = throughput:compute;

	[Pipeline:extension_rays/pipe]
		descriptorsets = extension_rays/desc
		                 rt_hits/desc
		                 rt_rays/desc
		                 scene_geometry/common_state
		                 $materials/materials;

[Module:raytracing] path = modules/raytracing.rg;
	dependency   = extension_rays/rp;
	scene_module = scene_geometry;
	accel        = $accel;
	hits         = rt_hits;
	rays         = rt_rays;