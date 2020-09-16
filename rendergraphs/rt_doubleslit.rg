[Module:scene_geometry] path = modules/geometry.rg;

[Image:phase_accumbuffer]
	arraysize					 = 8;
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba16;

[Image:aperture]
	per_swapchain_image          = false;
	inherit_swapchain_resolution = false;
	format                       = r32;
	size                         = 256 256;
	transfer_destination         = true;
	levels                       = full;

[Image:aperture_partitions]
	per_swapchain_image          = false;
	inherit_swapchain_resolution = false;
	format                       = r32;
	size                         = 256 256;
	levels                       = full;
	transfer_destination         = true;

[DescriptorSet:output_mip_access_test_0]
	textures = aperture<0>:allgraphics;

[DescriptorSet:output_mip_access_test_1]
	textures = aperture<3>:allgraphics;

[Module:aperture_mips] path = modules/compute.rg;
	[DescriptorSet:aperture_mips/desc]
		storageimages = aperture<0-8>:compute;
	[Shader:aperture_mips/shader]
		path = shaders/compute_mipmaps.comp.spv;
	[RenderPass:aperture_mips/rp]
		dependencies = gbuffer/gbuffer;

[Module:aperture_partitioning] path = modules/compute.rg;
	[DescriptorSet:aperture_partitioning/desc]
		textures      = aperture:compute;
		storageimages = aperture_partitions<0-8>:compute;
	[Shader:aperture_partitioning/shader]
		path = shaders/aperture_partitioning.comp.spv;
	[RenderPass:aperture_partitioning/rp]
		dependencies = gbuffer/gbuffer;
		dependencies = aperture_mips/rp;

[DescriptorSet:output_aperture]
	textures = aperture:allgraphics;

[DescriptorSet:aperture]
	textures = aperture:allgraphics;

# [Image:phase_shift_tx]
# 	per_swapchain_image          = false;
# 	inherit_swapchain_resolution = false;
# 	format                       = r32;
# 	size                         = 1024 1024;
# 	transfer_destination         = true;
# 	transfer_source              = true;

# [DescriptorSet:output_phase_shift_tx]
# 	textures = phase_shift_tx:allgraphics;

[Image:specle_accumulation]
	per_swapchain_image          = false;
	inherit_swapchain_resolution = false;
	format                       = rgba32;
	transfer_destination         = true;

[DescriptorSet:output_specle_accumulation]
	textures = specle_accumulation:allgraphics;

[Image:accumulation]
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba32;
	transfer_source              = true;

[Module:gbuffer] path = modules/gbuffer.rg;
	[DescriptorSet:gbuffer/desc]
		ubos           = scene_geometry/vp:allgraphics
		                 common_state:allgraphics;
		storagebuffers = scene_geometry/transformations:allgraphics;

	[Shader:gbuffer/frag]
		path = shaders/gbuffer_no_textures.frag.spv;

	[Pipeline:gbuffer/pipeline]
		assets = scene_geometry/scene;

	# [Pipeline:gbuffer/pipeline_jittered]
	# 	assets = scene_geometry/scene;

[Image:ray_direction]
	inherit_swapchain_resolution = true;
	format                       = rgba32;

# [Module:rt_occlusion] path = modules/raytraced_occlusion.rg;
# 	[AccelerationStructure:rt_occlusion/accel]
# 		asset = scene_geometry/scene;

# 	[DescriptorSet:rt_occlusion/raytracing]
# 		storageimages = gbuffer/position:raygen #ray origin
# 		                ray_direction:raygen;

# 	[RenderPass:rt_shadows/raytracer]
# 		dependencies = gbuffer/gbuffer;

# [Module:rt_shadows] path = modules/raytraced_shadows.rg;
# 	[AccelerationStructure:rt_shadows/accel]
# 		asset = scene_geometry/scene;

# 	[DescriptorSet:rt_shadows/raytracing]
# 		textures = gbuffer/position:raygen;

# 	[RenderPass:rt_shadows/raytracer]
# 		dependencies = gbuffer/gbuffer;

[Module:aperture_cdf] path = modules/importance_sample_aperture.rg;
	# [RenderPass:aperture_cdf/pdf_computation/rp]
	# 	enabled = false;
	# [RenderPass:aperture_cdf/cdf_computation/cdf_u/rp]
	# 	enabled = false;
	# [RenderPass:aperture_cdf/cdf_computation/cdf_v/rp]
	# 	enabled = false;

	[DescriptorSet:aperture_cdf/pdf_computation/desc]
		storageimages = aperture:compute
		                aperture_cdf/cdf_images/pdf:compute;
		# storageimages = phase_shift_tx:compute
		#                 aperture_cdf/pdf:compute;

[Module:occlusion_ray_directions] path = modules/compute.rg;
	[Shader:occlusion_ray_directions/shader]
		path = shaders/occlusion_ray_directions.comp.spv;

	[DescriptorSet:occlusion_ray_directions/desc]
		storageimages = ray_direction:compute;

[Buffer:waveoptic_settings] hostvisible = true;
[Buffer:common_state]       hostvisible = true;
[Buffer:lights]             hostvisible = true;
[Buffer:spectral_lights]    hostvisible = true;

[Image:accumulation]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[Image:raw_image]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[DescriptorSet:output_raw_image]
	textures = raw_image:allgraphics;

[Buffer:aperture_settings] hostvisible = true;

[Module:aperture_diffraction] path = modules/compute.rg;
	[Shader:aperture_diffraction/shader]
		path = shaders/aperture_diffraction.comp.spv;

	[RenderPass:aperture_diffraction/rp]
		dependencies = specle/rp
		               gbuffer/gbuffer
		               aperture_cdf/cdf_computation/cdf_v/rp;

	[DescriptorSet:aperture_diffraction/desc]
		ubos           = scene_geometry/vp:compute
		                 common_state:compute
		                 waveoptic_settings:compute;
		storagebuffers = lights:compute spectral_lights:compute aperture_settings:compute;
		storageimages  = phase_accumbuffer:compute
		                 raw_image:compute
		                 gbuffer/position:compute
		                 gbuffer/normal:compute
		                 aperture_cdf/cdf_images/cdf:compute;
		                 # phase_shift_tx:compute
		                 # rt_occlusion/hit:compute;
		textures       = aperture_cdf/cdf_images/pdf:compute
		                 aperture:compute;

######## Hologram recording
[Module:hologram_geometry] path = modules/geometry.rg;

[DescriptorSet:hologram_gbuffer_wire_desc]
	ubos           = hologram_geometry/vp:allgraphics
	                 common_state:allgraphics;
	storagebuffers = scene_geometry/transformations:allgraphics;

[DescriptorSet:gbuffer_wire_desc]
	ubos           = scene_geometry/vp:allgraphics
	                 common_state:vertex;
	storagebuffers = hologram_geometry/transformations:allgraphics;

[Module:gbuffer_wire] path = modules/gbuffer_pipeline.rg;
	[Shader:gbuffer_wire/frag]
		path = shaders/gbuffer_no_textures.frag.spv;

	[Pipeline:gbuffer_wire/pipeline]
		assets         = hologram_geometry/scene;
		descriptorsets = gbuffer_wire_desc;
		polygonmode    = line;

	[RenderPass:gbuffer/gbuffer]
		pipelines = gbuffer_wire/pipeline;

[Module:hologram_gbuffer_wire] path = modules/gbuffer_pipeline.rg;
	[Shader:hologram_gbuffer_wire/frag]
		path = shaders/gbuffer_no_textures.frag.spv;

	[Pipeline:hologram_gbuffer_wire/pipeline]
		assets         = scene_geometry/scene;
		descriptorsets = hologram_gbuffer_wire_desc;
		polygonmode    = line;

[Module:hologram_view] path = modules/gbuffer.rg;
	[Shader:hologram_view/frag]
		path = shaders/gbuffer_no_textures.frag.spv;

	[DescriptorSet:hologram_view/desc]
		ubos           = hologram_geometry/vp:allgraphics
		                 common_state:vertex;
		storagebuffers = hologram_geometry/transformations:allgraphics;

	[Pipeline:hologram_view/pipeline]
		assets = hologram_geometry/scene;

	[RenderPass:hologram_view/gbuffer]
		pipelines = hologram_gbuffer_wire/pipeline;
		enabled   = false;

[Module:hologram_materials] path = modules/materials.rg;

[Module:hologram_deferred] path = modules/compute.rg;
	[Shader:hologram_deferred/shader]
		path = shaders/basic_deferred.comp.spv;

	[DescriptorSet:hologram_deferred/desc]
		ubos           = hologram_geometry/vp:compute
		                 common_state:compute;
		textures       = hologram_view/normal:compute
		                 hologram_view/position:compute;
		storageimages  = hologram_view/objectidx:compute
		                 raw_image:compute;
		storagebuffers = hologram_materials/albedo:compute
		                 hologram_materials/roughness:compute
		                 lights:compute;

	[RenderPass:hologram_deferred/rp]
		dependencies = hologram_view/gbuffer;
		enabled      = false;

[Image:hologram_sample_pdf]
	transfer_source = true;
	format = r32;

[Image:hologram_sample_cdf]
	transfer_destination = true;
	transfer_source = true;
	format = r32;

[Image:hologram_sample_cdf_tmp]
	transfer_destination = true;
	format = r32;

[DescriptorSet:output_hologram_sample_pdf]
	textures = hologram_sample_pdf:allgraphics;
[DescriptorSet:output_hologram_sample_cdf]
	textures = hologram_sample_cdf:allgraphics;

[Module:hologram_geometry_pdf] path = modules/compute.rg;
	[Shader:hologram_geometry_pdf/shader]
		path = shaders/pdf_from_visible_geometry.comp.spv;

	[DescriptorSet:hologram_geometry_pdf/desc]
		storageimages = hologram_view/normal:compute
		                hologram_sample_pdf:compute;

	[RenderPass:hologram_geometry_pdf/rp]
		dependencies = hologram_view/gbuffer;

[Module:compute_hologram_geometry_cdf] path = modules/compute_cdf.rg;
	[DescriptorSet:compute_hologram_geometry_cdf/cdf_u/desc]
		storageimages = hologram_sample_cdf_tmp:compute
		                hologram_sample_cdf:compute;

	[DescriptorSet:compute_hologram_geometry_cdf/cdf_v/desc]
		storageimages = hologram_sample_cdf_tmp:compute
		                hologram_sample_cdf:compute;

	[RenderPass:compute_hologram_geometry_cdf/cdf_u/rp]
		dependencies = hologram_geometry_pdf/rp;
		enabled = false;

	[RenderPass:compute_hologram_geometry_cdf/cdf_v/rp]
		enabled = false;

[Module:specle] path = modules/compute.rg;
	[Shader:specle/shader]
		path = shaders/specle_aperture.comp.spv;

	[DescriptorSet:specle/desc]
		ubos           = hologram_geometry/vp:compute
		                 common_state:compute
		                 waveoptic_settings:compute;
		storagebuffers = lights:compute aperture_settings:compute;
		storageimages  = hologram_view/position:compute
		                 hologram_view/normal:compute
		                 specle_accumulation:compute
		                 # phase_shift_tx:compute
						 aperture:compute
		                 hologram_sample_cdf:compute
		                 hologram_sample_pdf:compute;

	[RenderPass:specle/rp]
		dependencies = hologram_view/gbuffer
	                   compute_hologram_geometry_cdf/cdf_v/rp;
		enabled      = false;

[Module:accumulation] path = modules/xma.rg;
	[RenderPass:accumulation/compute/rp]
		dependencies = hologram_deferred/rp aperture_diffraction/rp;

	[DescriptorSet:accumulation/compute/desc]
		ubos          = scene_geometry/vp:compute
		                common_state:compute;
		storageimages = raw_image:compute accumulation:compute;

[Module:tonemapping] path = modules/tonemapping.rg;
	[RenderPass:tonemapping/compute/rp]
		dependencies = accumulation/compute/rp;

	[DescriptorSet:tonemapping/compute/desc]
		storageimages = accumulation:compute imgui/output:compute;

[Module:overlay] path = modules/compute.rg;
	[Shader:overlay/shader] path = shaders/overlay.comp.spv;

	[DescriptorSet:overlay/desc]
		ubos          = scene_geometry/vp:compute
		                common_state:compute;
		textures      = gbuffer/position:compute
		                gbuffer/normal:compute;
		storageimages = imgui/output:compute
		                gbuffer/objectidx:compute;

	[RenderPass:overlay/rp]
		dependencies = tonemapping/compute/rp;

######## Imgui output
[Module:imgui] path = modules/imgui.rg;
	[RenderPass:imgui/imgui]
		# dependencies = tonemapping/compute/rp;
		dependencies = aperture_partitioning/rp;
		dependencies = overlay/rp;

	[Image:imgui/output]
		transfer_source = true;
