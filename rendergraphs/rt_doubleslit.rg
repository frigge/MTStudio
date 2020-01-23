[Module:scene_geometry] path = modules/geometry.rg;

[Image:phase_accumbuffer]
	arraysize					 = 32;
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba32;

# [DescriptorSet:output_phase_accumbuffer]
# 	textures = phase_accumbuffer:allgraphics;

[Image:transmission]
	per_swapchain_image          = false;
	inherit_swapchain_resolution = false;
	format                       = r32;
	size                         = 256 256;
	transfer_destination         = true;

[DescriptorSet:transmission]
	textures = transmission:allgraphics;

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

[Module:mc_nslit] path = modules/compute.rg;
	[Shader:mc_nslit/shader]
		path = shaders/aperture_diffraction.comp.spv;

	[RenderPass:mc_nslit/rp]
		dependencies    = rt_shadows/raytracer;
		pretransitions  = imgui/output:general
		                  gbuffer/normal:general
		                  gbuffer/position:general
		                  transmission:general;
		posttransitions = imgui/output:shaderreadonlyoptimal
		                  gbuffer/normal:shaderreadonlyoptimal
		                  gbuffer/position:shaderreadonlyoptimal
		                  transmission:shaderreadonlyoptimal;

	[DescriptorSet:mc_nslit/desc]
		ubos          = scene_geometry/mvp:compute imgui/settings:compute;
		storageimages = phase_accumbuffer:compute
		                accumbuffer:compute
		                gbuffer/position:compute
		                gbuffer/normal:compute
						transmission:compute
		                imgui/output:compute;

[Module:frauenhofer_nslit] path = modules/compute.rg;
	[Shader:frauenhofer_nslit/shader]
		path = shaders/frauenhofer_diffraction.comp.spv;

	[RenderPass:frauenhofer_nslit/rp]
		enabled         = false;
		dependencies    = gbuffer/gbuffer;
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