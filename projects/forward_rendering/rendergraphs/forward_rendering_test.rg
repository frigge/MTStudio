[Include:scene_geometry] path = modules/geometry.rg;

[Buffer:lights] hostvisible = true;
[Buffer:common_state] hostvisible = true;

[Include:pbr_materials] path = modules/materials.rg;

[Include:shadow] path = modules/shadow_pass.rg;
	scene_geometry = scene_geometry;
	size           = 1024;

[Include:forward] path = modules/forward_rendering.rg;
	scene_geometry = scene_geometry;
	outputs        = imgui/output;
	lights         = lights;
	dependency     = shadow/rp;

	[Shader:forward/vert] path = shaders/pbr_forward.vert.spv;
	[Shader:forward/frag] path = shaders/pbr_forward_shadow.frag.spv;

	[DescriptorSet:forward/desc]
		textures = shadow/depth:allgraphics;
		ubos     = shadow/vp:allgraphics;

	[Pipeline:forward/pipeline]
		descriptorsets = forward/desc pbr_materials/materials;

######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	final_pass = forward/rp;
