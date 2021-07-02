[Include:scene_geometry] path = modules/geometry.rg;

[Include:hits] path = modules/hits.rg;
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

[Include:ssao] path = modules/ssao.rg;
    gbuffer         = hits/hits_read_only;
    dependency      = gbuffer/gbuffer;
    geometry        = scene_geometry;

[Include:sky] path = modules/sky.rg;
	dependency     = ssao/comp/rp gbuffer/gbuffer;
	scene_geometry = scene_geometry;
	materials      = pbr_materials;
	gbuffer        = gbuffer/gbuffer;

	[Shader:sky/sky/shader]
		path = shaders/sky_ao.comp.spv;

	[DescriptorSet:sky/sky/desc]
		textures = ssao/img:compute;

[Include:accumulation] path = modules/xma.rg;
	dependency = sky/sky/rp;

	[DescriptorSet:accumulation/compute/desc]
		ubos          = scene_geometry/common_state:compute;
		storageimages = sky/sky_out:compute accumulation:compute;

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
