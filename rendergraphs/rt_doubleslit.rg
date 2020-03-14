[Image:debug]
	format = r32;
	# size   = 256 256;

[DescriptorSet:output_debug]
	textures = debug:allgraphics;

[Module:scene_geometry] path = modules/geometry.rg;

[Image:phase_accumbuffer]
	arraysize					 = 32;
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba32;

[Image:aperture]
	per_swapchain_image          = false;
	inherit_swapchain_resolution = false;
	format                       = r32;
	size                         = 256 256;
	transfer_destination         = true;

[Image:phase_shift_tx]
	per_swapchain_image          = false;
	inherit_swapchain_resolution = false;
	format                       = r32;
	size                         = 1024 1024;
	transfer_destination         = true;
	transfer_source              = true;

[DescriptorSet:output_phase_shift_tx]
	textures = phase_shift_tx:allgraphics;

[Image:specle_accumulation]
	per_swapchain_image          = false;
	inherit_swapchain_resolution = false;
	format                       = rgba32;
	size                         = 1024 1024;
	transfer_destination         = true;

[DescriptorSet:aperture]
	textures = aperture:allgraphics;

[Image:accumbuffer]
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba32;
	transfer_source              = true;

[Module:gbuffer] path = modules/gbuffer.rg;
	[DescriptorSet:gbuffer/desc]
		ubos           = scene_geometry/mvp:allgraphics;
		storagebuffers = scene_geometry/transformations:allgraphics;

	[Pipeline:gbuffer/pipeline]
		assets = scene_geometry/scene;

[Image:ray_direction]
	inherit_swapchain_resolution = true;
	format                       = rgba32;

[Module:rt_occlusion] path = modules/raytraced_occlusion.rg;
	[AccelerationStructure:rt_occlusion/accel]
		asset = scene_geometry/scene;

	[DescriptorSet:rt_occlusion/raytracing]
		storageimages = gbuffer/position:raygen #ray origin
		                ray_direction:raygen;

	[RenderPass:rt_shadows/raytracer]
		dependencies = gbuffer/gbuffer;

# [Module:rt_shadows] path = modules/raytraced_shadows.rg;
# 	[AccelerationStructure:rt_shadows/accel]
# 		asset = scene_geometry/scene;

# 	[DescriptorSet:rt_shadows/raytracing]
# 		textures = gbuffer/position:raygen;

# 	[RenderPass:rt_shadows/raytracer]
# 		dependencies = gbuffer/gbuffer;

[Module:aperture_cdf] path = modules/importance_sample_aperture.rg;
	[DescriptorSet:aperture_cdf/pdf_computation/desc]
		storageimages = aperture:compute aperture_cdf/pdf:compute;

[Module:occlusion_ray_directions] path = modules/compute.rg;
	[Shader:occlusion_ray_directions/shader]
		path = shaders/occlusion_ray_directions.comp.spv;

	[DescriptorSet:occlusion_ray_directions/desc]
		storageimages = ray_direction:compute;

[Buffer:waveoptic_settings]

[Module:aperture_diffraction] path = modules/compute.rg;
	[Shader:aperture_diffraction/shader]
		path = shaders/aperture_diffraction.comp.spv;

	[RenderPass:aperture_diffraction/rp]
		dependencies = rt_shadows/raytracer aperture_cdf/cdf_computation/cdf_v/rp;

	[DescriptorSet:aperture_diffraction/desc]
		ubos          = scene_geometry/mvp:compute waveoptic_settings:compute;
		storageimages = phase_accumbuffer:compute
		                accumbuffer:compute
		                gbuffer/position:compute
		                gbuffer/normal:compute
		                aperture:compute
		                aperture_cdf/cdf:compute
		                phase_shift_tx:compute
		                # rt_shadows/light_visibility:compute
		                rt_occlusion/hit:compute
		                imgui/output:compute
						debug:compute;
		textures      = aperture_cdf/pdf:compute;

[Buffer:hologram_view]
[Module:hologram_view] path = modules/gbuffer.rg;
	[DescriptorSet:hologram_view/desc]
		ubos           = hologram_view:allgraphics;
		storagebuffers = scene_geometry/transformations:allgraphics;

	[Pipeline:hologram_view/pipeline]
		assets = scene_geometry/scene;

[Module:specle] path = modules/compute.rg;
	[Shader:specle/shader]
		path = shaders/specle_aperture.comp.spv;

	[DescriptorSet:specle/desc]
		ubos          = hologram_view:compute waveoptic_settings:compute;
		storageimages = hologram_view/position:compute
		                hologram_view/normal:compute
		                specle_accumulation:compute
		                phase_shift_tx:compute;

	[RenderPass:specle/rp]
		dependencies    = hologram_view/gbuffer;
		enabled         = false;

[Module:imgui] path = modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = aperture_diffraction/rp;
	[Image:imgui/output]
		transfer_source = true;