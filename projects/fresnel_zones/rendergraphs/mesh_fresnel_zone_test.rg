[Buffer:zone_positions]
[Buffer:zone_indices]

[Buffer:parameters]
	hostvisible         = true;
	per_swapchain_image = true;

[Include:fresnel_zone_plates] path = modules/compute.rg;
	shaderpath = shaders/fresnel_zone_plates.comp.spv;

	[RenderPass:fresnel_zone_plates/rp]
		size = 1024 1024;

	[DescriptorSet:fresnel_zone_plates/desc]
		ubos          = parameters:compute;
		storageimages = imgui/output:compute;

######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	final_pass = fresnel_zone_plates/rp;

[Image:imgui/output]
	format = rgba32;
	size   = 1024 1024;
