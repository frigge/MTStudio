[Buffer:viewports]      hostvisible = true;
[Buffer:viewport_setup] hostvisible = true;
[Buffer:multiview_indirect] hostvisible = true;

[Include:viewport_generation] path = modules/compute.rg;
	shaderpath = shaders/viewport_generation.comp.spv;

	[Pipeline:viewport_generation/pipe]
		descriptorsets = scene_geometry/common_state
		                 viewport_generation/desc;

	[DescriptorSet:viewport_generation/desc]
		storagebuffers = viewports:compute
		                 viewport_setup:compute;