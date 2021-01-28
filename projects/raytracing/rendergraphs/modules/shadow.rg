[Shader:raygen_shader]
	path = shaders/general_anyhit.rgen.spv;

[Shader:anyhit_shader]
	path = shaders/general_anyhit.rahit.spv;

[Shader:miss_shader]
	path = shaders/general_anyhit.rmiss.spv;

[Buffer:instancedata]
	transfer_destination = true;

[AccelerationStructure:accel]
	asset           = $scene_module/scene;
	instancedata    = instancedata;
	transformations = $scene_module/transformations;

[DescriptorSet:desc]
	accelerationstructures = accel:raygen;
	storageimages          = $hits/miss:raygen
	                         $rays/origin:raygen
	                         $rays/direction:raygen
	                         $rays/tmax:raygen;

[Pipeline:pipe]
	type              = raytracing;
	assets            = $scene_module/scene;
	descriptorsets    = desc;
	shaders           = raygen_shader:raygen:main
	                    anyhit_shader:anyhit:main
	                    miss_shader:miss:main;
	maxrecursiondepth = 1;

[RenderPass:rp]
	dependencies = $dependency;
	pipelines    = pipe;