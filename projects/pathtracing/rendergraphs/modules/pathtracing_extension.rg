[Module:logic] path = modules/compute.rg;
	shaderpath = shaders/pathtracing_logic.comp.spv;
	dependency = $dependency;

	[DescriptorSet:logic/desc]
		storagebuffers = settings:compute;
		storageimages = $throughput:compute
		                $throughput_light:compute;
		storagebuffers = $lights:compute;

	[Pipeline:logic/pipe]
		descriptorsets = logic/desc
		                 $rt_hits/desc
		                 $rt_rays/desc
		                 $sd_rays/desc
		                 $scene_geometry/common_state;


[Module:eval_diffuse] path = modules/compute.rg;
	shaderpath = shaders/eval_diffuse.comp.spv;
	dependency = logic/rp;

	[DescriptorSet:eval_diffuse/desc]
		storagebuffers = settings:compute;
		storageimages = $throughput:compute
		                $throughput_light:compute;

	[Pipeline:eval_diffuse/pipe]
		descriptorsets = eval_diffuse/desc
		                 $rt_hits/desc
		                 $rt_rays/desc
		                 $sd_rays/desc
		                 $scene_geometry/common_state;

#[Module:eval_pbr_material] path = modules/compute.rg;
#	shaderpath = shaders/eval_pbr_material.comp.spv;
#	dependency = logic/rp;
#
#	[DescriptorSet:eval_pbr_material/desc]
#		storagebuffers = settings:compute;
#		storageimages = $throughput:compute
#		                $throughput_light:compute;
#
#	[Pipeline:eval_pbr_material/pipe]
#		descriptorsets = eval_pbr_material/desc
#		                 $rt_hits/desc
#		                 $rt_rays/desc
#		                 $sd_rays/desc
#		                 $scene_geometry/common_state
#		                 $materials/materials;


[Module:raytracing] path = modules/raytracing.rg;
	dependency   = eval_diffuse/rp;
#	dependency   = eval_pbr_material/rp;
	scene_module = scene_geometry;
	accel        = accel;
	hits         = rt_hits;
	rays         = rt_rays;

[Module:shadow] path = modules/shadow.rg;
	dependency   = eval_diffuse/rp;
#	dependency   = eval_pbr_material/rp;
	scene_module = scene_geometry;
	accel        = accel;
	hits         = sd_hits;
	rays         = sd_rays;


[Module:light] path = modules/compute.rg;
	shaderpath = shaders/pathtracing_light.comp.spv;
	dependency = raytracing/rp
	             shadow/rp;

	[DescriptorSet:light/desc]
		storagebuffers = settings:compute;
		storageimages = $throughput:compute
		                $throughput_light:compute
		                $accumulation:compute;

	[Pipeline:light/pipe]
		descriptorsets = light/desc
		                 $rt_hits/desc
		                 $sd_hits/desc;
