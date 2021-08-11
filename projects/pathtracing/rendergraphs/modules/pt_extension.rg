[Include:pre] path = modules/compute.rg;
	shaderpath = shaders/pt_pre.comp.spv;
	dependency = $dependency;

	[DescriptorSet:pre/desc]
		storageimages = path_accumulator:compute;
		storagebuffers = area_lights:compute;

	[Pipeline:pre/pipe]
		descriptorsets = pre/desc
		                 pt_common
		                 scene_geometry/common_state
		                 hits/desc
		                 rays_closesthit/desc
		                 rays_anyhit/desc;


[Include:pt_diffuse] path = modules/compute.rg;
	shaderpath = shaders/pt_diffuse.comp.spv;
	dependency = pre/rp;

	[Pipeline:pt_diffuse/pipe]
		descriptorsets = pt_common
		                 scene_geometry/common_state
		                 hits/desc
		                 rays_closesthit/desc
		                 rays_anyhit/desc;
#		                 pbr_materials/materials;

#[Include:pt_pbr_material] path = modules/compute.rg;
#	shaderpath = shaders/pt_pbr_material.comp.spv;
#	dependency = pre/rp;
#
#	[Pipeline:pt_pbr_material/pipe]
#		descriptorsets = pt_common
#		                 scene_geometry/common_state
#		                 rt_rays/desc
#		                 sd_rays/desc
#		                 hits/desc_read_only
#		                 pbr_materials/materials;


[Include:raytracing] path = modules/raytracing.rg;
	dependency   = pt_diffuse/rp;
#	               pt_pbr_material/rp;
	scene_module = scene_geometry;
	accel        = accel;
	rays         = rays_closesthit;
	hits         = hits;

[Include:shadow] path = modules/shadow.rg;
	dependency   = pt_diffuse/rp;
#	               pt_pbr_material/rp;
	scene_module = scene_geometry;
	accel        = accel;
	rays         = rays_anyhit;
	hits         = miss;


[Include:post] path = modules/compute.rg;
	shaderpath = shaders/pt_post.comp.spv;
	dependency = raytracing/rp
	             shadow/rp;

	[DescriptorSet:post/desc]
		storageimages = path_accumulator:compute;
		storagebuffers = area_lights:compute;

	[Pipeline:post/pipe]
		descriptorsets = post/desc
		                 pt_common
		                 scene_geometry/common_state
		                 hits/desc_read_only
		                 miss/desc
		                 rays_closesthit/desc_read_only;
