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

[Image:aperture_cdf]
	format               = r32;
	size                 = 256 257;
	transfer_source      = true;
	transfer_destination = true;

[Image:tmp_aperture_cdf]
	format               = r32;
	size                 = 256 257;
	transfer_destination = true;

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

[Module:rt_shadows] path = modules/raytraced_shadows.rg;
	[AccelerationStructure:rt_shadows/accel]
		asset = scene_geometry/scene;

	[DescriptorSet:rt_shadows/raytracing]
		textures = gbuffer/position:raygen;

	[RenderPass:rt_shadows/raytracer]
		dependencies = gbuffer/gbuffer;

#compute PDF from aperture image
[Image:aperture_pdf]
	format          = r32;
	size            = 256 256;
	transfer_source = true;

[DescriptorSet:output_pdf]
	textures = aperture_pdf:allgraphics;

[DescriptorSet:output_cdf]
	textures = aperture_cdf:allgraphics;

[Module:sobol] path = modules/compute.rg;
	[Shader:sobol/shader] path = shaders/sobel.comp.spv;
	[DescriptorSet:sobol/desc]
		storageimages = aperture:compute
		                aperture_pdf:compute;

	[RenderPass:sobol/rp]
		pretransitions  = aperture:general
                          aperture_pdf:general;
		posttransitions = aperture:shaderreadonlyoptimal
		                  aperture_pdf:shaderreadonlyoptimal;

[Module:aperture_cdf_computation] path = modules/compute_cdf.rg;
	[DescriptorSet:aperture_cdf_computation/cdf_u/desc]
		storageimages = tmp_aperture_cdf:compute
		                aperture_cdf:compute;

	[RenderPass:aperture_cdf_computation/cdf_u/rp]
		dependencies   = sobol/rp;
		pretransitions = aperture_cdf:general
		                 aperture_pdf:general;

	[RenderPass:aperture_cdf_computation/cdf_v/rp]
		posttransitions = aperture_cdf:shaderreadonlyoptimal
		                  aperture_pdf:shaderreadonlyoptimal;

[Module:mc_nslit] path = modules/compute.rg;
	[Shader:mc_nslit/shader]
		path = shaders/aperture_diffraction.comp.spv;

	[RenderPass:mc_nslit/rp]
		dependencies    = rt_shadows/raytracer aperture_cdf_computation/cdf_v/rp;
		pretransitions  = imgui/output:general
		                  gbuffer/normal:general
		                  gbuffer/position:general
		                  phase_shift_tx:general
		                  aperture:general;

		posttransitions = imgui/output:shaderreadonlyoptimal
		                  gbuffer/normal:shaderreadonlyoptimal
		                  gbuffer/position:shaderreadonlyoptimal
		                  aperture:shaderreadonlyoptimal
		                  phase_shift_tx:shaderreadonlyoptimal
		                  rt_shadows/light_visibility:shaderreadonlyoptimal;

	[DescriptorSet:mc_nslit/desc]
		ubos          = scene_geometry/mvp:compute imgui/settings:compute;
		storageimages = phase_accumbuffer:compute
		                accumbuffer:compute
		                gbuffer/position:compute
		                gbuffer/normal:compute
		                aperture:compute
		                phase_shift_tx:compute
		                rt_shadows/light_visibility:compute
		                imgui/output:compute;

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
		ubos          = hologram_view:compute imgui/settings:compute;
		storageimages = hologram_view/position:compute
		                hologram_view/normal:compute
		                specle_accumulation:compute
		                phase_shift_tx:compute;

	[RenderPass:specle/rp]
		dependencies    = hologram_view/gbuffer;
		enabled         = false;
		pretransitions  = hologram_view/normal:general
		                  hologram_view/position:general
		                  phase_shift_tx:general;
		posttransitions = hologram_view/normal:shaderreadonlyoptimal
		                  hologram_view/position:shaderreadonlyoptimal
		                  phase_shift_tx:shaderreadonlyoptimal;

[Module:frauenhofer_nslit] path = modules/compute.rg;
	[Shader:frauenhofer_nslit/shader]
		path = shaders/frauenhofer_diffraction.comp.spv;

	[RenderPass:frauenhofer_nslit/rp]
		enabled         = false;
		dependencies    = gbuffer/gbuffer specle/rp;
		pretransitions  = imgui/output:shaderreadonlyoptimal     -> general
		                  gbuffer/normal:shaderreadonlyoptimal   -> general
		                  gbuffer/position:shaderreadonlyoptimal -> general;
		posttransitions = imgui/output:general     -> shaderreadonlyoptimal
		                  gbuffer/normal:general   -> shaderreadonlyoptimal
		                  gbuffer/position:general -> shaderreadonlyoptimal;

	[DescriptorSet:frauenhofer_nslit/desc]
		ubos          = scene_geometry/mvp:compute imgui/settings:compute;
		storageimages = accumbuffer:compute
		                gbuffer/position:compute
		                gbuffer/normal:compute
		                imgui/output:compute;

[Module:imgui] path = modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = frauenhofer_nslit/rp mc_nslit/rp;
	[Image:imgui/output]
		transfer_source = true;