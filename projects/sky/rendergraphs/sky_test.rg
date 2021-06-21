# [Include:sky] path = modules/sky.rg;

[Image:sky] format = rgba32;

[Include:scene_geometry] path = modules/geometry.rg;

[Buffer:common_state] hostvisible = true;
[Buffer:lights] hostvisible = true;

[Include:pbr_materials] path = modules/materials.rg;

[Include:forward] path = modules/forward_rendering.rg;
	scene_geometry = scene_geometry;
	outputs        = imgui/output;
	lights         = lights;

	[Shader:forward/vert] path = shaders/pbr_forward.vert.spv;
	[Shader:forward/frag] path = shaders/pbr_forward.frag.spv;

	[Pipeline:forward/pipeline]
		descriptorsets = forward/desc pbr_materials/materials;

######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	final_pass = forward/rp;