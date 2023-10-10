[Include:template] path = modules/compute.rg;
	shaderpath = shaders/template.comp.spv;

	[DescriptorSet:template/desc]
		storageimages = imgui/output:compute;

######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	final_pass = template/rp;

[Image:red_image]
	format          = r32;
	size            = 1920 1080;
	transfer_source = true;

	[DescriptorSet:red_image_output]
		textures = red_image:allgraphics;

[Include:red] path = modules/compute.rg;
	shaderpath = shaders/template.comp.spv;

	[DescriptorSet:red/desc]
		storageimages = red_image:compute;

	[RenderPass:red/rp]
		size    = 1920 1080;
		outputs = swapchain1;