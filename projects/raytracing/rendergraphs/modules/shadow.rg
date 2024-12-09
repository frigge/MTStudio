# Interface:
#   dependency
#   accel
#   rays

[Buffer:binding_table]
	hostvisible    = true;
	device_address = true;

[Shader:raygen_shader]
	path = shaders/general_anyhit.rgen.spv;

[Shader:anyhit_shader]
	path = shaders/general_anyhit.rahit.spv;

[Shader:miss_shader]
	path = shaders/general_anyhit.rmiss.spv;

[DescriptorSet:desc]
	accelerationstructures = $accel:raygen;

[Pipeline:pipe]
	type               = raytracing;
	assets             = $scene_geometry/scene;
	descriptorsets     = desc
	                     $rays/desc_read_only
	                     $miss/desc;
	shaders            = raygen_shader:raygen:main
	                     anyhit_shader:anyhit:main
	                     miss_shader:miss:main;
	maxrecursiondepth  = 1;
	shaderbindingtable = binding_table;

[RenderPass:rp]
	dependencies = $dependency;
	pipelines    = pipe;
