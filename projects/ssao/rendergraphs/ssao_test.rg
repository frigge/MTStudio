[Include:scene_geometry] path = modules/geometry.rg;

[Include:gbuffer] path = modules/gbuffer.rg;
	asset = scene_geometry/scene;

	[Shader:gbuffer/vert] path = shaders/gbuffer_jittered.vert.spv;

	[Pipeline:gbuffer/pipeline]
	    descriptorsets = scene_geometry/common_state
		                 pbr_materials/materials
						 gbuffer/desc;

	[DescriptorSet:gbuffer/desc]
		storagebuffers = scene_geometry/transformations:allgraphics;

[Include:pbr_materials] path = modules/materials.rg;

[Buffer:lights] hostvisible = true;
[Image:raw_image]
	format                       = rgba32;
	inherit_swapchain_resolution = true;


[Image:accumulation]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[Image:sky]
	format               = rgba32;
	levels               = all;
	transfer_destination = true;
	transfer_source      = true;

[DescriptorSet:output_sky]
	textures = sky:allgraphics;

[Include:shadow] path = modules/shadow_pass.rg;
	scene_geometry = scene_geometry;
	size           = 1024;

	[Shader:shadow/vert] path = shaders/forward_jittered.vert.spv;

[Image:ssao_image]
	format                       = r32;
	inherit_swapchain_resolution = true;

[Include:ssao] path = modules/ssao.rg;
    output_image    = ssao_image;
    gbuffer         = gbuffer;
    dependency      = gbuffer/gbuffer;
    geometry        = scene_geometry;

[Include:deferred_compute] path = modules/compute.rg;
	shaderpath = shaders/pbr_deferred_shadows.comp.spv;
	dependency = shadow/rp ssao/rp gbuffer/gbuffer;

	[Pipeline:deferred_compute/pipe]
	    descriptorsets = scene_geometry/common_state
		                 pbr_materials/materials
						 gbuffer/gbuffer
						 deferred_compute/desc
						 shadow/shadow;

	[DescriptorSet:deferred_compute/desc]
		storageimages  = raw_image:compute;
		storagebuffers = lights:compute;
		textures       = sky:compute
		                 ssao_image:compute;

[Include:accumulation] path = modules/xma.rg;
	dependency = deferred_compute/rp;

	[DescriptorSet:accumulation/compute/desc]
		ubos          = scene_geometry/common_state:compute;
		storageimages = raw_image:compute accumulation:compute;

[Include:tonemapping] path = modules/tonemapping.rg;
	dependency = accumulation/compute/rp;

	[DescriptorSet:tonemapping/compute/desc]
		textures      = accumulation:compute;
		storageimages = imgui/output:compute;

[Include:overlay] path = modules/compute.rg;
	shaderpath = shaders/overlay.comp.spv;
	dependency = tonemapping/compute/rp;

	[DescriptorSet:overlay/desc]
		ubos          = scene_geometry/vp:compute scene_geometry/common_state:compute;
		textures      = gbuffer/position:compute gbuffer/normal:compute;
		storageimages = imgui/output:compute gbuffer/objectidx:compute;

[Include:imgui] path = ../rendergraphs/modules/imgui.rg;
	final_pass = overlay/rp;
