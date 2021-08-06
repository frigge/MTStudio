[Include:scene_geometry] path = modules/geometry.rg;

[Image:accumulation]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[Buffer:common_state] hostvisible = true;
[Buffer:lights] hostvisible = true;

[Include:pbr_materials] path = modules/materials.rg;

[Include:hits] path = modules/hits.rg;
[Include:gbuffer] path = modules/gbuffer.rg;
	asset = scene_geometry/scene;
	hits  = hits;

	[Shader:gbuffer/vert] path = shaders/gbuffer_jittered.vert.spv;

	[Pipeline:gbuffer/pipeline]
	    descriptorsets = scene_geometry/common_state
		                 pbr_materials/materials
						 gbuffer/desc;

	[DescriptorSet:gbuffer/desc]
		storagebuffers = scene_geometry/transformations:allgraphics;

[Image:accumulation]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[Include:ssao] path = modules/ssao.rg;
    gbuffer         = hits/hits_read_only;
    dependency      = gbuffer/gbuffer;
    geometry        = scene_geometry;

[Include:sky] path = modules/sky.rg;
	dependency     = ssao/rp gbuffer/gbuffer;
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

######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	final_pass = tonemapping/compute/rp;