[Module:scene_geometry] path = modules/geometry.rg;

# [Image:gbuffer]
# 	format                       = rgba32;
# 	inherit_swapchain_resolution = true;
# 	sampled                      = true;

[Image:phase_accumbuffer]
	arraysize					 = 16;
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba32;

[Image:accumbuffer]
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba32;

[Module:infinite_plane_gbuffer] path = modules/compute.rg;
	[Shader:infinite_plane_gbuffer/shader]
		path = shaders/infinite_plane.comp.spv;

	[RenderPass:infinite_plane_gbuffer/rp]
		pretransitions  = imgui/output:shaderreadonlyoptimal -> general;
		posttransitions = imgui/output:general -> shaderreadonlyoptimal;

	[DescriptorSet:infinite_plane_gbuffer/desc]
		ubos          = scene_geometry/mvp:compute imgui/settings:compute;
		storageimages = phase_accumbuffer:compute
		                accumbuffer:compute
		                imgui/output:compute;

[Module:imgui] path = modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = infinite_plane_gbuffer/rp;