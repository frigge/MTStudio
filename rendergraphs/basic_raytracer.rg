[Buffer:mvp]
	size = 192;

[Shader:raygen]
	path = shaders/raygen.rgen.spv;

[Shader:anyhit]
	path = shaders/anyhit.rahit.spv;

[AccelerationStructure:scene]
	asset = scene;

[Image:shadow_ray_origins]
	format = rgba32;

[Image:shadow_ray_directions]
	format = rgba32;

[Image:light_visibility]
	format = r8;

[Module:basic_gbuffer_module]
	path = ../rendergraphs/basic_gbuffer_module.rg;
	[DescriptorSet:gbuffer]
		ubos = mvp:allgraphics;

[DescriptorSet:raytracing]
	textures               = gbuffer_normal:raygen;
	storageimages          = light_visibility:raygen;
	accelerationstructures = scene:raygen;

[Pipeline:raytracer]
	type           = raytracing;
	descriptorsets = raytracing;
	assets         = scene;
	shaders        = raygen:raygen:main anyhit:anyhit:main;

[RenderPass:raytracer]
	pipelines = raytracer;

[Shader:deferred_rt_shadows]
	path = shaders/diffuse_forward.frag.spv;

[Module:deferred]
	path = ../rendergraphs/basic_deferred_module.rg;
	[Pipeline:deferred]
		shaders = deferred_vertex:vertex:main deferred_rt_shadows:fragment:main;

	[DescriptorSet:deferred]
		textures = gbuffer_normal:allgraphics light_visibility:allgraphics;
		ubos = mvp:allgraphics;

	[RenderPass:deferred]
		dependencies = raytracer;
		pipelines    = deferred;