[Module:scene_geometry] path = modules/geometry.rg;

[Module:gbuffer] path = modules/gbuffer.rg;
	[Shader:gbuffer/vert] path = shaders/gbuffer_jittered.vert.spv;
	[DescriptorSet:gbuffer/desc]
		ubos           = scene_geometry/vp:allgraphics common_state:allgraphics;
		storagebuffers = scene_geometry/transformations:allgraphics texture_indices:allgraphics;
		textures       = albedo_textures:allgraphics specular_textures:allgraphics;

	[Pipeline:gbuffer/pipeline]
		assets = scene_geometry/scene;

[Module:pbr_materials] path = modules/materials.rg;

[Buffer:lights] hostvisible = true;

[Buffer:common_state] hostvisible = true;

[Image:raw_image]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[Image:accumulation]
	format                       = rgba32;
	inherit_swapchain_resolution = true;
	
[Image:albedo_textures]   arraysize = 256;
[Image:specular_textures] arraysize = 256;

[Buffer:texture_indices] hostvisible = true;

[Image:sky]
	format               = rgba32;
	transfer_destination = true;

[Module:sky_cdf_images] path = modules/cdf_images.rg;

[Module:sky_pdf] path = modules/compute.rg;
	[Shader:sky_pdf/shader]
		path = shaders/compute_pdf.hlsl.spv;

	[Pipeline:sky_pdf/pipe]
		shaders = sky_pdf/shader:compute:rgba32;

	[DescriptorSet:sky_pdf/desc]
		storageimages = sky:compute
		                sky_cdf_images/pdf:compute;

[Module:sky_cdf] path = modules/compute_cdf.rg;
	[DescriptorSet:sky_cdf/cdf_u/desc]
		storageimages = sky_cdf_images/cdf_tmp:compute
		                sky_cdf_images/cdf:compute;

	[DescriptorSet:sky_cdf/cdf_v/desc]
		storageimages = sky_cdf_images/cdf_tmp:compute
		                sky_cdf_images/cdf:compute;

	[RenderPass:sky_cdf/cdf_u/rp]
		dependencies = sky_pdf/rp;

[Module:deferred_compute] path = modules/compute.rg;
	[Shader:deferred_compute/shader]
		path = shaders/basic_deferred.comp.spv;
	
	[DescriptorSet:deferred_compute/desc]
		ubos           = scene_geometry/vp:compute common_state:compute;
		textures       = gbuffer/normal:compute
		                 gbuffer/position:compute
		                 gbuffer/uv:compute
		                 albedo_textures:compute
		                 specular_textures:compute
						 sky:compute;
		storageimages  = gbuffer/objectidx:compute raw_image:compute;
		storagebuffers = pbr_materials/albedo:compute
		                 pbr_materials/roughness:compute
						 texture_indices:compute
		                 lights:compute;

	[RenderPass:deferred_compute/rp]
		dependencies = gbuffer/gbuffer;

[Module:accumulation] path = modules/accumulation.rg;
	[RenderPass:accumulation/compute/rp]
		dependencies = deferred_compute/rp;

	[DescriptorSet:accumulation/compute/desc]
		ubos          = scene_geometry/vp:compute common_state:compute;
		storageimages = raw_image:compute accumulation:compute;

[Module:tonemapping] path = modules/tonemapping.rg;
	[RenderPass:tonemapping/compute/rp]
		dependencies = accumulation/compute/rp;

	[DescriptorSet:tonemapping/compute/desc]
		storageimages = accumulation:compute imgui/output:compute;

[Module:overlay] path = modules/compute.rg;
	[Shader:overlay/shader] path = shaders/overlay.comp.spv;

	[DescriptorSet:overlay/desc]
		ubos          = scene_geometry/vp:compute common_state:compute;
		textures      = gbuffer/position:compute gbuffer/normal:compute;
		storageimages = imgui/output:compute gbuffer/objectidx:compute;

	[RenderPass:overlay/rp]
		dependencies = tonemapping/compute/rp;

[Module:imgui] path = ../rendergraphs/modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = overlay/rp;
		dependencies = tonemapping/compute/rp;
		dependencies = deferred_compute/rp;