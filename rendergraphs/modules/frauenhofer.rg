[Include:frauenhofer_nslit] path = modules/compute.rg;
	shaderpath = shaders/frauenhofer_diffraction.comp.spv;
	dependency = gbuffer/gbuffer specle/rp;

	[RenderPass:frauenhofer_nslit/rp]
		enabled = false;

	[DescriptorSet:frauenhofer_nslit/desc]
		ubos          = scene_geometry/vp:compute imgui/settings:compute;
		textures      = gbuffer/position:compute
		                gbuffer/normal:compute;
		storageimages = accumbuffer:compute
		                imgui/output:compute;