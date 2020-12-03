[Module:scene_geometry] path = modules/geometry.rg;

[Buffer:common_state] hostvisible = true;
[Buffer:lf_settings]  hostvisible = true;

[Module:lf] path = modules/compute.rg;
	shaderpath = shaders/lightfield.comp.spv;

	[DescriptorSet:lf/desc]
		ubos = scene_geometry/vp:compute
		       common_state:compute
			   lf_settings:compute;

		storageimages = imgui/output:compute;

######## Imgui output
## Buffers for the GUI itself
[Module:imgui] path = modules/imgui.rg;
	final_pass = lf/rp;

	[Image:imgui/output]
		format = rgba32;