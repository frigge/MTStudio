# Interface:
#   scene_module
#   rays
#   hits
#   dependency

[Shader:raygen_shader]
	path = shaders/general_closesthit.rgen.spv;

[Shader:closesthit_shader]
	path = shaders/general_closesthit.rchit.spv;

[Shader:anyhit_shader]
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
	shaders           = raygen_shader:raygen:main
	                    closesthit_shader:closesthit:main
	                    miss_shader:miss:main;
	maxrecursiondepth = 1;

[RenderPass:rp]
	dependencies = $dependency;
	pipelines    = pipe;