[Shader:primary_raygen]
	path = shaders/rt_gbuffer.rgen.spv;

[Shader:primary_closesthit]
	path = shaders/rt_gbuffer.rchit.spv;

[Shader:primary_miss]
	path = shaders/rt_gbuffer.rmiss.spv;

[AccelerationStructure:accel]
	asset = $asset;
	instancedata = rt_gbuffer/instancedata;
	transformations = $transformations;

[Buffer:instancedata]

[Image:position]
	format                       = rgba16;
	inherit_swapchain_resolution = true;

[Image:normal]
	format = rgba16;
	inherit_swapchain_resolution = true;

[DescriptorSet:desc]
	accelerationstructures = accel:raygen;
	storageimages          = position:raygen
						   	 normal:raygen;
    ubos = $vp:raygen;

[Pipeline:rt_gbuffer]
	type              = raytracing;
	descriptorsets    = desc;
	shaders           = primary_raygen:raygen:main
	                    primary_closesthit:closesthit:main
	                    primary_miss:miss:main;
	maxrecursiondepth = 1;

[RenderPass:rt_gbuffer]
	pipelines = rt_gbuffer;

[DescriptorSet:output_rt_gbuffer_position]
	textures = position:allgraphics;

[DescriptorSet:output_rt_gbuffer_normal]
	textures = normal:allgraphics;