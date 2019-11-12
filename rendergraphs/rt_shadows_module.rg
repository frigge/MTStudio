[Buffer:mvp]
	size = 192;

[Shader:raygen]
	path = shaders/raygen.rgen.spv;

[Shader:anyhit]
	path = shaders/anyhit.rahit.spv;

[Shader:miss]
	path = shaders/miss.rmiss.spv;

[AccelerationStructure:scene]
	asset = scene;

[Image:light_visibility]
	format = rgba8;

[Module:basic_gbuffer_module]
	path = ../rendergraphs/basic_gbuffer_module.rg;
	[DescriptorSet:gbuffer]
		ubos = mvp:allgraphics;

[DescriptorSet:raytracing]
	#ubos = 
	#storagebuffers = 
	accelerationstructures = scene:raygen;
	textures               = gbuffer_position:raygen gbuffer_normal:raygen;
	storageimages          = light_visibility:raygen;

[Pipeline:raytracer]
	type           = raytracing;
	descriptorsets = raytracing;
	assets         = scene;
	shaders        = raygen:raygen:main miss:miss:main anyhit:anyhit:main;

[RenderPass:raytracer]
	pipelines = raytracer;

[Shader:deferred_rt_shadows]
	path = shaders/diffuse_forward.frag.spv;

[Module:deferred]
	path = ../rendergraphs/basic_deferred_module.rg;
	[Pipeline:deferred]
		shaders = deferred_vertex:vertex:main deferred_rt_shadows:fragment:main;

	[DescriptorSet:deferred]
		ubos     = mvp:allgraphics;
		textures = light_visibility:allgraphics;

	[RenderPass:deferred]
		# dependencies = raytracer;
		pipelines    = deferred;

[DescriptorSet:output_normal]
	textures = gbuffer_normal:allgraphics;

[DescriptorSet:output_position]
	textures = gbuffer_position:allgraphics;