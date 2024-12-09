# Interface:
#   dependency
#   scene_module
#   accel
#   rays
#   hits
#
[Buffer:binding_table]
	device_address = true;
	hostvisible    = true;

[Shader:raygen_shader]
	path = shaders/general_closesthit.rgen.spv;

[Shader:closesthit_shader]
	path = shaders/general_closesthit.rchit.spv;

[Shader:miss_shader]
	path = shaders/general_closesthit.rmiss.spv;

[DescriptorSet:desc]
	accelerationstructures = $accel:raygen;

[Pipeline:pipe]
	type                = raytracing;
	assets              = $scene_geometry/scene;
	descriptorsets      = desc
	                      $rays/desc_read_only
	                      $hits/desc
	                      $scene_geometry/desc;
	shaders             = raygen_shader:raygen:main
	                      closesthit_shader:closesthit:main
	                      miss_shader:miss:main;
	maxrecursiondepth   = 1;
	shaderbindingtable  = binding_table;

[RenderPass:rp]
	dependencies = $dependency;
	pipelines    = pipe;
