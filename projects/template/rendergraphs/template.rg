[Include:template] path = modules/compute.rg;
	shaderpath = shaders/template.comp.spv;

	[DescriptorSet:template/desc]
		storageimages = imgui/output:compute;

######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	final_pass = template/rp;