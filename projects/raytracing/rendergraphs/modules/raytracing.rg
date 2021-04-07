[Shader:raygen_shader]
	path = shaders/general_closesthit.rgen.spv;

[Shader:closesthit_shader]
	path = shaders/general_closesthit.rchit.spv;

[Shader:miss_shader]
	path = shaders/general_closesthit.rmiss.spv;

[Buffer:instancedata]
	transfer_destination = true;

[AccelerationStructure:accel]
	asset           = $scene_module/scene;
	instancedata    = instancedata;
	transformations = $scene_module/transformations;

[DescriptorSet:desc]
	accelerationstructures = accel:raygen;

[Pipeline:pipe]
	type              = raytracing;
	assets            = $scene_module/scene;
	descriptorsets    = desc
	                    $hits/desc
	                    $rays/desc
	                    $scene_module/desc;
	shaders           = raygen_shader:raygen:main
	                    closesthit_shader:closesthit:main
	                    miss_shader:miss:main;
	maxrecursiondepth = 1;

[RenderPass:rp]
	dependencies = $dependency;
	pipelines    = pipe;