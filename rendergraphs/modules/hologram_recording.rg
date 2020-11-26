[Module:hologram_geometry] path = geometry.rg;

[Image:specle_accumulation]
	per_swapchain_image          = false;
	inherit_swapchain_resolution = false;
	format                       = rgba32;
	transfer_destination         = true;
	size                         = 1024 1024;

[DescriptorSet:output_specle_accumulation]
	textures = specle_accumulation:allgraphics;

[DescriptorSet:hologram_gbuffer_wire_desc]
	ubos           = hologram_geometry/vp:allgraphics
	                 $common_state:allgraphics;
	storagebuffers = $scene_module/transformations:allgraphics;

[DescriptorSet:gbuffer_wire_desc]
	ubos           = $scene_module/vp:allgraphics
	                 $common_state:vertex;
	storagebuffers = hologram_geometry/transformations:allgraphics;

[Module:gbuffer_wire] path = gbuffer_pipeline.rg;
	[Shader:gbuffer_wire/frag]
		path = shaders/gbuffer_no_textures.frag.spv;

	[Pipeline:gbuffer_wire/pipeline]
		assets         = hologram_geometry/scene;
		descriptorsets = gbuffer_wire_desc;
		polygonmode    = line;

[Module:hologram_gbuffer_wire] path = gbuffer_pipeline.rg;
	[Shader:hologram_gbuffer_wire/frag]
		path = shaders/gbuffer_no_textures.frag.spv;

	[Pipeline:hologram_gbuffer_wire/pipeline]
		assets         = $scene_module/scene;
		descriptorsets = hologram_gbuffer_wire_desc;
		polygonmode    = line;

[Module:hologram_view] path = gbuffer.rg;
	asset = hologram_geometry/scene;
	[Shader:hologram_view/frag]
		path = shaders/gbuffer_no_textures.frag.spv;

	[DescriptorSet:hologram_view/desc]
		ubos           = hologram_geometry/vp:allgraphics
		                 $common_state:vertex;
		storagebuffers = hologram_geometry/transformations:allgraphics;

	[RenderPass:hologram_view/gbuffer]
		pipelines = hologram_gbuffer_wire/pipeline;
		enabled   = false;

[Module:hologram_materials] path = materials.rg;

[Module:hologram_deferred] path = compute.rg;
	shaderpath = shaders/basic_deferred.comp.spv;
	dependency = hologram_view/gbuffer;

	[DescriptorSet:hologram_deferred/desc]
		ubos           = hologram_geometry/vp:compute
		                 $common_state:compute;
		textures       = hologram_view/normal:compute
		                 hologram_view/position:compute;
		storageimages  = hologram_view/objectidx:compute
		                 $deferred_output:compute;
		storagebuffers = hologram_materials/albedo:compute
		                 hologram_materials/roughness:compute
		                 $lights:compute;

	[RenderPass:hologram_deferred/rp]
		enabled = false;

[Module:hologram_cdf_images] path = cdf_images.rg;

[Module:hologram_geometry_pdf] path = compute.rg;
	shaderpath = shaders/pdf_from_visible_geometry.comp.spv;
	dependency = hologram_view/gbuffer;

	[DescriptorSet:hologram_geometry_pdf/desc]
		storageimages = hologram_view/normal:compute
		                hologram_cdf_images/pdf:compute;

[Module:compute_hologram_geometry_cdf] path = compute_cdf.rg;
	pdf_image     = hologram_cdf_images/pdf;
    cdf_image     = hologram_cdf_images/cdf;
	tmp_cdf_image = hologram_cdf_images/cdf_tmp;

	[RenderPass:compute_hologram_geometry_cdf/cdf_u/rp]
		dependencies = hologram_geometry_pdf/rp;
		enabled = false;

	[RenderPass:compute_hologram_geometry_cdf/cdf_v/rp]
		enabled = false;

[Module:specle] path = compute.rg;
	shaderpath = shaders/specle_aperture.comp.spv;
	dependency = compute_hologram_geometry_cdf/cdf_v/rp;

	[DescriptorSet:specle/desc]
		ubos           = hologram_geometry/vp:compute
		                 $common_state:compute
		                 $settings:compute;
		storagebuffers = $lights:compute $aperture_settings:compute;
		storageimages  = hologram_view/position:compute
		                 hologram_view/normal:compute
		                 specle_accumulation:compute
						 $aperture:compute
		                 hologram_cdf_images/pdf:compute;
		textures       = hologram_cdf_images/cdf:compute;

	[RenderPass:specle/rp]
		enabled = false;