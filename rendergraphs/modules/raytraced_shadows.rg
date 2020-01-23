[Shader:rg]
	path = shaders/raygen.rgen.spv;

[Shader:ah]
	path = shaders/anyhit.rahit.spv;

[Shader:m]
	path = shaders/miss.rmiss.spv;

[Buffer:lights]

[Image:light_visibility]
	per_swapchain_image          = true;
	inherit_swapchain_resolution = true;
	format                       = r8;

[AccelerationStructure:accel]

[DescriptorSet:raytracing]
	accelerationstructures = accel:raygen;
	storageimages          = light_visibility:raygen;
	ubos                   = lights:raygen;

[Pipeline:raytracer]
	type              = raytracing;
	descriptorsets    = raytracing;
	shaders           = rg:raygen:main
	                    ah:anyhit:main
	                    m:miss:main;
	maxrecursiondepth = 10;

[RenderPass:raytracer]
	pretransitions  = light_visibility: shaderreadonlyoptimal -> general;
	posttransitions = light_visibility: general -> shaderreadonlyoptimal;
	pipelines = raytracer;

[DescriptorSet:output_light_visibility]
	textures = light_visibility:allgraphics;