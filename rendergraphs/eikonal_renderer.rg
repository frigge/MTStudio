[Module:scene_geometry] path = modules/geometry.rg;

[Shader:volume_vert]
	path = shaders/volume_vert.vert.spv;

[Shader:wavefront_vert]
	path = shaders/wavefront_vert.vert.spv;

[Shader:constant]
	path = shaders/constant.frag.spv;

[Shader:constant_color]
	path = shaders/constant_color.frag.spv;

[Image:direction_volume]
	format = rgba32;
	size = 128 128 128;

[Image:radiance_volume]
	format = r32;
	size = 128 128 128;

# [Image:volume_visualization]
# 	format = rgba8;

[Image:volume]
	format = r32;
	size = 128 128 128;

[Module:sphere_volume] path = modules/compute.rg;
	[DescriptorSet:sphere_volume/desc]
		storageimages = volume:compute;
	[Shader:sphere_volume/shader]
		path = shaders/sphere_volume.comp.spv;

[Module:wavefront_vis] path = modules/wavefront_vis.rg;
	[DescriptorSet:wavefront_vis/init]
		ubos = imgui/settings:compute light_view:compute;

	[DescriptorSet:wavefront_vis/step]
		ubos          = imgui/settings:compute;
		storageimages = volume:compute
		                direction_volume:compute
		                radiance_volume:compute;

	[Pipeline:wavefront_vis/vis]
		descriptorsets = volume_visualization;
		polygonmode    = point;
		shaders        = wavefront_vert:vertex:main constant_color:fragment:main;

	[RenderPass:wavefront_vis/init]
		dependencies = sphere_volume/rp;

[DescriptorSet:volume_visualization]
	ubos = scene_geometry/mvp:vertex;

[Pipeline:volume_visualization]
	assets         = scene_geometry/scene_no_uv;
	descriptorsets = volume_visualization;
	polygonmode    = line;
	shaders        = volume_vert:vertex:main constant:fragment:main;

[Image:volume_visualization]
	format = rgba8;

[Image:depth]
	format               = d32;
	per_swapchain_images = true;

[RenderPass:volume_visualization]
	# dependencies = wavefront_vis/step;
	pipelines  = volume_visualization wavefront_vis/vis;
	outputs    = volume_visualization;
	# outputs    = imgui/output;
	depthimage = depth;
	# depth = true;
	cleardepth = 1;
	clearcolor = 0 0 0 0;

[Shader:eikonal_camera]
	path = shaders/eikonal_camera.comp.spv;

[Module:raymarcher] path = modules/raymarcher.rg;
	[DescriptorSet:raymarcher/raymarcher]
		ubos          = scene_geometry/mvp:compute;
		textures      = volume_visualization:compute
		                depth:compute;
		storageimages = imgui/output:compute
		                volume:compute;

	[Pipeline:raymarcher/raymarcher]
		shaders = eikonal_camera:compute:main;

	[RenderPass:raymarcher/raymarcher]
		dependencies    = volume_visualization;
		pretransitions  = imgui/output: shaderreadonlyoptimal -> general
						  depth: depthstencilattachment -> shaderreadonlyoptimal;
		posttransitions = imgui/output: general -> shaderreadonlyoptimal
						  depth: shaderreadonlyoptimal -> depthstencilattachment;

[Buffer:light_view]

[Module:imgui] path = modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = raymarcher/raymarcher;
		# dependencies = volume_visualization;