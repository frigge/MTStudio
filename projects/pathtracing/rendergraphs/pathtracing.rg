[Module:scene_geometry] path = modules/geometry.rg;

[Shader:primary_raygen]
	path = shaders/pathtracing.rgen.spv;

[Shader:primary_closesthit]
	path = shaders/pathtracing.rchit.spv;

[Shader:primary_miss]
	path = shaders/pathtracing.rmiss.spv;

[Shader:shadow_raygen]
	path = shaders/shadow.rgen.spv;

[Shader:shadow_anyhit]
	path = shaders/shadow.rahit.spv;

[Shader:shadow_miss]
	path = shaders/shadow.rmiss.spv;

[AccelerationStructure:accel]
	asset           = scene_geometry/scene;
	instancedata    = instancedata;
	transformations = scene_geometry/transformations;

[Buffer:instancedata]
	transfer_destination = true;

[Buffer:settings]

[Module:hits] path = modules/rt_hits.rg;

[Image:color]
	format = rgba8;
	inherit_swapchain_resolution = true;

[Image:hitpoint]
	format = rgba16;
	inherit_swapchain_resolution = true;

[DescriptorSet:closesthit_desc]
	accelerationstructures = accel:raygen;
	storageimages          = color:raygen
	                         hits/normal:raygen
	                         hits/tangent:raygen
	                         hits/uv:raygen
	                         hits/depth:raygen
	                         hitpoint:raygen;

	ubos = scene_geometry/vp:raygen;

	storagebuffers = scene_geometry/normal:closesthit
	                 scene_geometry/tangent:closesthit
	                 scene_geometry/uv:closesthit
	                 scene_geometry/indices:closesthit;

[Pipeline:closesthit_pipeline]
	type              = raytracing;
	assets            = scene_geometry/scene;
	descriptorsets    = closesthit_desc;
	shaders           = primary_raygen:raygen:main
	                    primary_closesthit:closesthit:main
	                    primary_miss:miss:main;
	maxrecursiondepth = 1;

[DescriptorSet:shadow_desc]
	accelerationstructures = accel:raygen;
	storageimages          = color:raygen
	                         imgui/output:raygen
	                         hits/normal:raygen
	                         hits/tangent:raygen
	                         hits/uv:raygen
	                         hits/depth:raygen
	                         hitpoint:raygen;

	ubos = settings:raygen;

[Pipeline:shadow_pipeline]
	type              = raytracing;
	assets            = scene_geometry/scene;
	descriptorsets    = shadow_desc;
	shaders           = shadow_raygen:raygen:main
	                    shadow_anyhit:anyhit:main
	                    shadow_miss:miss:main;
	maxrecursiondepth = 1;

[RenderPass:pathtracing]
	pipelines = closesthit_pipeline
	            shadow_pipeline;

[Module:imgui] path = ../rendergraphs/modules/imgui.rg;
	final_pass = pathtracing;