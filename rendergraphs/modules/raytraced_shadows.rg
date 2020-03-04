[Shader:rg]
	path = shaders/raygen.rgen.spv;

[Shader:ah]
	path = shaders/anyhit.rahit.spv;

[Shader:m]
	path = shaders/miss.rmiss.spv;

[Buffer:lights]

[Image:light_visibility]
	per_swapchain_image          = false;
	inherit_swapchain_resolution = true;
	format                       = r8;

[Buffer:instancedata]
	transfer_destination = true;

[AccelerationStructure:accel]
	instancedata = instancedata;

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
	pretransitions  = light_visibility: general;
	pipelines = raytracer;

# [DescriptorSet:output_light_visibility]
# 	textures = light_visibility:allgraphics;