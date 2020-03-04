[Module:frauenhofer_nslit] path = modules/compute.rg;
	[Shader:frauenhofer_nslit/shader]
		path = shaders/frauenhofer_diffraction.comp.spv;

	[RenderPass:frauenhofer_nslit/rp]
		enabled         = false;
		dependencies    = gbuffer/gbuffer specle/rp;

	[DescriptorSet:frauenhofer_nslit/desc]
		ubos          = scene_geometry/mvp:compute imgui/settings:compute;
		storageimages = accumbuffer:compute
		                gbuffer/position:compute
		                gbuffer/normal:compute
		                imgui/output:compute;