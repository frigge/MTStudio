[Shader:raygen]
	path = shaders/general_closesthit.rgen.spv;

[Shader:closesthit]
	path = shaders/general_closesthit.rchit.spv;

[Shader:miss]
	path = shaders/general_closesthit.rmiss.spv;

[Buffer:instancedata]
	transfer_destination = true;

[AccelerationStructure:accel]
	asset           = $scene_module/scene;
	instancedata    = instancedata;
	transformations = $scene_module/transformations;

[DescriptorSet:desc]
	accelerationstructures = accel:raygen;
	storageimages          = $hits/normal:raygen
	                         $hits/tangent:raygen
	                         $hits/uv:raygen
	                         $hits/depth:raygen
							 $rays/origin:raygen
							 $rays/direction:raygen;

	storagebuffers = $scene_module/normal:closesthit
	                 $scene_module/tangent:closesthit
	                 $scene_module/uv:closesthit
	                 $scene_module/indices:closesthit;

[Pipeline:pipe]
	type              = raytracing;
	assets            = $scene_module/scene;
	descriptorsets    = desc;
	shaders           = raygen:raygen:main
	                    closesthit:closesthit:main
	                    miss:miss:main;
	maxrecursiondepth = 1;

[RenderPass:rp]
	dependencies = $dependency;
	pipelines    = closesthit_pipeline;