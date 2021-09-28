[Include:pre] path = modules/compute.rg;
	dependency = $dependency;
	shaderpath = shaders/pt_pre.comp.spv;

	[DescriptorSet:pre/desc]
		storageimages  = $radiance:compute;
		storagebuffers = $area_lights:compute;

	[Pipeline:pre/pipe]
		descriptorsets = pre/desc
		                 $scene_geometry/common_state
		                 $pt_common
		                 $hits/desc
		                 $rays_closesthit/desc
		                 $rays_anyhit/desc;

[Shader:pt_diffuse_shader] path = shaders/pt_diffuse.comp.spv;
[Pipeline:pt_diffuse_pipe]
	type           = compute;
	shaders        = pt_diffuse_shader:compute:main;
	descriptorsets = $scene_geometry/common_state
	                 $pt_common
	                 $hits/desc
	                 $rays_closesthit/desc
	                 $rays_anyhit/desc;

[Shader:pt_pbr_material_shader] path = shaders/pt_pbr_material.comp.spv;
[Pipeline:pt_pbr_material_pipe]
	type           = compute;
	shaders        = pt_pbr_material_shader:compute:main;
	descriptorsets = $scene_geometry/common_state
	                 $pt_common
	                 $hits/desc
	                 $rays_closesthit/desc
	                 $rays_anyhit/desc
	                 $materials;

[Shader:pt_microfacet_shader] path = shaders/pt_microfacet.comp.spv;
[Pipeline:pt_microfacet_pipe]
	type           = compute;
	shaders        = pt_microfacet_shader:compute:main;
	descriptorsets = $scene_geometry/common_state
	                 $pt_common
	                 $hits/desc
	                 $rays_closesthit/desc
	                 $rays_anyhit/desc
	                 $microfacet/desc;

[RenderPass:pt_material]
	pipelines    = pt_diffuse_pipe
	               pt_pbr_material_pipe
	               pt_microfacet_pipe;
	dependencies = pre/rp;

[Include:closesthit] path = modules/raytracing.rg;
	dependency     = pt_material;
	scene_geometry = $scene_geometry;
	accel          = $accel;
	rays           = $rays_closesthit;
	hits           = $hits;

[Include:anyhit] path = modules/shadow.rg;
	dependency     = pt_material;
	scene_geometry = $scene_geometry;
	accel          = $accel;
	rays           = $rays_anyhit;
	miss           = $miss;

[Include:post] path = modules/compute.rg;
	shaderpath = shaders/pt_post.comp.spv;
	dependency = closesthit/rp
	             anyhit/rp;

	[DescriptorSet:post/desc]
		storageimages  = $radiance:compute;
		storagebuffers = $area_lights:compute;

	[Pipeline:post/pipe]
		descriptorsets = post/desc
		                 $scene_geometry/common_state
		                 $pt_common
		                 $hits/desc_read_only
		                 $miss/desc
		                 $rays_closesthit/desc_read_only;
