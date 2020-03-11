[Module:scene_geometry] path = modules/geometry.rg;

[Module:gbuffer] path = modules/gbuffer.rg;
	[DescriptorSet:gbuffer/desc]
		ubos           = scene_geometry/mvp:allgraphics;
		storagebuffers = scene_geometry/transformations:allgraphics;

	[Pipeline:gbuffer/pipeline]
		assets = scene_geometry/scene;

[Buffer:colors]
	hostvisible = true;

[Image:raw_image]
	format                       = rgba32;
	inherit_swapchain_resolution = true;
	
[Module:deferred_compute] path = modules/compute.rg;
	[Shader:deferred_compute/shader]
		path = shaders/basic_deferred.comp.spv;
	
	[DescriptorSet:deferred_compute/desc]
		ubos           = scene_geometry/mvp:compute;
		textures       = gbuffer/normal:compute;
		# storageimages  = gbuffer/objectidx:compute imgui/output:compute;
		storageimages  = gbuffer/objectidx:compute raw_image:compute;
		storagebuffers = colors:compute;

	[RenderPass:deferred_compute/rp]
		dependencies = gbuffer/gbuffer;

[Module:tonemapping] path = modules/tonemapping.rg;
	[RenderPass:tonemapping/compute/rp]
		dependencies = deferred_compute/rp;

	[DescriptorSet:tonemapping/compute/desc]
		# storageimages = imgui/output:compute imgui/output:compute;
		storageimages = raw_image:compute imgui/output:compute;

[Module:imgui] path = ../rendergraphs/modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = tonemapping/compute/rp;
		# dependencies = deferred_compute/rp;