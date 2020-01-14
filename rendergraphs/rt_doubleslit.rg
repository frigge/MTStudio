[Module:scene_geometry] path = modules/geometry.rg;

[Image:phase_accumbuffer]
	arraysize					 = 32;
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba32;

[Image:accumbuffer]
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba32;
	transfer_source              = true;

[Module:gbuffer] path = modules/gbuffer.rg;
	[DescriptorSet:gbuffer/desc]
		ubos = scene_geometry/mvp:allgraphics;

	[Pipeline:gbuffer/pipeline]
		assets = scene_geometry/scene;

[Module:mc_nslit] path = modules/compute.rg;
	[Shader:mc_nslit/shader]
		path = shaders/aperture_diffraction.comp.spv;

	[RenderPass:mc_nslit/rp]
		dependencies    = gbuffer/gbuffer;
		pretransitions  = imgui/output:shaderreadonlyoptimal -> general
		                  gbuffer/normal:shaderreadonlyoptimal -> general
		                  gbuffer/position:shaderreadonlyoptimal -> general;
		posttransitions = imgui/output:general -> shaderreadonlyoptimal
		                  gbuffer/normal:general -> shaderreadonlyoptimal
		                  gbuffer/position:general -> shaderreadonlyoptimal;

	[DescriptorSet:mc_nslit/desc]
		ubos          = scene_geometry/mvp:compute imgui/settings:compute;
		storageimages = phase_accumbuffer:compute
		                accumbuffer:compute
		                gbuffer/position:compute
		                gbuffer/normal:compute
		                imgui/output:compute;

[Module:frauenhofer_nslit] path = modules/compute.rg;
	[Shader:frauenhofer_nslit/shader]
		path = shaders/frauenhofer_diffraction.comp.spv;

	[RenderPass:frauenhofer_nslit/rp]
		enabled         = false;
		dependencies    = gbuffer/gbuffer;
		pretransitions  = imgui/output:shaderreadonlyoptimal -> general
		                  gbuffer/normal:shaderreadonlyoptimal -> general
		                  gbuffer/position:shaderreadonlyoptimal -> general;
		posttransitions = imgui/output:general -> shaderreadonlyoptimal
		                  gbuffer/normal:general -> shaderreadonlyoptimal
		                  gbuffer/position:general -> shaderreadonlyoptimal;

	[DescriptorSet:frauenhofer_nslit/desc]
		ubos          = scene_geometry/mvp:compute imgui/settings:compute;
		storageimages = accumbuffer:compute
		                gbuffer/position:compute
		                gbuffer/normal:compute
		                imgui/output:compute;

[Module:imgui] path = modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = frauenhofer_nslit/rp mc_nslit/rp;
	[Image:imgui/output]
		transfer_source = true;