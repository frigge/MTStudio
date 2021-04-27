[Module:pre] path = modules/compute.rg;
	shaderpath = shaders/pt_pre.comp.spv;
	dependency = $dependency;

	[DescriptorSet:pre/desc]
		storagebuffers = settings:compute;
		storageimages = $throughput:compute
		                $throughput_light:compute;
		storagebuffers = $lights:compute;

	[Pipeline:pre/pipe]
		descriptorsets = pre/desc
		                 $rt_hits/desc
		                 $rt_rays/desc
		                 $sd_rays/desc
		                 $scene_geometry/common_state;


[Module:pt_diffuse] path = modules/compute.rg;
	shaderpath = shaders/pt_diffuse.comp.spv;
	dependency = pre/rp;

	[DescriptorSet:pt_diffuse/desc]
		storagebuffers = settings:compute;
		storageimages = $throughput:compute
		                $throughput_light:compute;

	[Pipeline:pt_diffuse/pipe]
		descriptorsets = pt_diffuse/desc
		                 $rt_hits/desc
		                 $rt_rays/desc
		                 $sd_rays/desc
		                 $scene_geometry/common_state;

#[Module:pt_pbr_material] path = modules/compute.rg;
#	shaderpath = shaders/pt_pbr_material.comp.spv;
#	dependency = pre/rp;
#
#	[DescriptorSet:pt_pbr_material/desc]
#		storagebuffers = settings:compute;
#		storageimages = $throughput:compute
#		                $throughput_light:compute;
#
#	[Pipeline:pt_pbr_material/pipe]
#		descriptorsets = pt_pbr_material/desc
#		                 $rt_hits/desc
#		                 $rt_rays/desc
#		                 $sd_rays/desc
#		                 $scene_geometry/common_state
#		                 $materials/materials;


[Module:raytracing] path = modules/raytracing.rg;
	dependency   = pt_diffuse/rp;
#	dependency   = pt_pbr_material/rp;
	scene_module = scene_geometry;
	accel        = accel;
	hits         = rt_hits;
	rays         = rt_rays;

[Module:shadow] path = modules/shadow.rg;
	dependency   = pt_diffuse/rp;
#	dependency   = pt_pbr_material/rp;
	scene_module = scene_geometry;
	accel        = accel;
	hits         = sd_hits;
	rays         = sd_rays;


[Module:post] path = modules/compute.rg;
	shaderpath = shaders/pt_post.comp.spv;
	dependency = raytracing/rp
	             shadow/rp;

	[DescriptorSet:post/desc]
		storagebuffers = settings:compute;
		storageimages = $throughput:compute
		                $throughput_light:compute
		                $accumulation:compute;

	[Pipeline:post/pipe]
		descriptorsets = post/desc
		                 $rt_hits/desc
		                 $sd_hits/desc;
