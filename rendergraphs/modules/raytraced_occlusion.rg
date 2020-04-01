[Image:hit]
	inherit_swapchain_resolution = true;
	format                       = r8;

[DescriptorSet:output_hit]
	textures = hit:allgraphics;

[Shader:rg]
	path = shaders/intersect_occlusion_rays.rgen.spv;

[Shader:ah]
	path = shaders/anyhit.rahit.spv;

[Shader:m]
	path = shaders/miss.rmiss.spv;

[Buffer:instancedata]
	transfer_destination = true;

[AccelerationStructure:accel]
	instancedata = instancedata;

[DescriptorSet:raytracing]
	accelerationstructures = accel:raygen;
	storageimages          = hit:raygen;

[Pipeline:raytracer]
	type              = raytracing;
	descriptorsets    = raytracing;
	shaders           = rg:raygen:main
	                    ah:anyhit:main
	                    m:miss:main;
	maxrecursiondepth = 10;

[RenderPass:raytracer]
	pipelines = raytracer;