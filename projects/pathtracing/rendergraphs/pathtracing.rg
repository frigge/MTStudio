[Module:scene_geometry] path = modules/geometry.rg;

[Shader:primary_raygen]
	path = shaders/pathtracing.rgen.spv;

[Shader:primary_closesthit]
	path = shaders/pathtracing.rchit.spv;

[Shader:primary_miss]
	path = shaders/pathtracing.rmiss.spv;

[AccelerationStructure:accel]
	asset           = scene_geometry/scene;
	instancedata    = instancedata;
	transformations = scene_geometry/transformations;

[Buffer:instancedata]
	transfer_destination = true;

[Buffer:settings]

[Module:hits] path = modules/rt_hits.rg;

[DescriptorSet:desc]
	accelerationstructures = accel:raygen;
	storageimages          = imgui/output:raygen
	                         hits/normal:raygen
	                         hits/tangent:raygen
	                         hits/uv:raygen
	                         hits/depth:raygen;

	ubos = scene_geometry/vp:raygen
	       settings:raygen;

	storagebuffers = scene_geometry/normal:closesthit
	                 scene_geometry/tangent:closesthit
	                 scene_geometry/uv:closesthit
	                 scene_geometry/indices:closesthit;

[Pipeline:closesthit_pipeline]
	type              = raytracing;
	assets            = scene_geometry/scene;
	descriptorsets    = desc;
	shaders           = primary_raygen:raygen:main
	                    primary_closesthit:closesthit:main
	                    primary_miss:miss:main;
	maxrecursiondepth = 1;

[RenderPass:pathtracing]
	pipelines = closesthit_pipeline;

[Module:imgui] path = ../rendergraphs/modules/imgui.rg;
	final_pass = pathtracing;