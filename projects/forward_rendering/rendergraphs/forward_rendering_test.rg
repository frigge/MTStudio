[Include:scene_geometry] path = modules/geometry.rg;

[Buffer:lights] hostvisible = true;
[Buffer:common_state] hostvisible = true;

[Include:forward] path = modules/forward_rendering.rg;
	scene_geometry = scene_geometry;
	outputs        = imgui/output;
	lights         = lights;

######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	final_pass = forward/rp;
