[Module:frauenhofer_nslit] path = modules/compute.rg;
	[Shader:frauenhofer_nslit/shader]
		path = shaders/frauenhofer_diffraction.comp.spv;

	[RenderPass:frauenhofer_nslit/rp]
		enabled         = false;
		dependencies    = gbuffer/gbuffer specle/rp;

	[DescriptorSet:frauenhofer_nslit/desc]
		ubos          = scene_geometry/vp:compute imgui/settings:compute;
		textures      = gbuffer/position:compute
		                gbuffer/normal:compute;
		storageimages = accumbuffer:compute
		                imgui/output:compute;