[Include:scene_geometry] path = modules/geometry.rg;

[Buffer:lights] hostvisible = true;

[Include:forward] path = modules/forward_rendering.rg;
	scene_geometry = scene_geometry;
	outputs        = imgui/output;
	lights         = lights;

[Buffer:bounding_boxes]
    hostvisible = true;

[Include:bbox_vis] path = modules/bbox_vis.rg;
	dependency     = forward/rp;
	scene_geometry = scene_geometry;
	bounding_boxes = bounding_boxes;

[Include:mix] path = modules/compute.rg;
	shaderpath = shaders/alpha_over.comp.spv;
	dependency = bbox_vis/rp;

	[DescriptorSet:mix/desc]
		textures      = bbox_vis/bbox:compute imgui/output:compute;
		storageimages = imgui/output:compute;

######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	final_pass = mix/rp;
