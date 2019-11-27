[Module:scene_geometry] path = modules/geometry.rg;

[Shader:volume_vert]
	path = shaders/volume_vert.vert.spv;

[Shader:wavefront_vert]
	path = shaders/wavefront_vert.vert.spv;

[Shader:constant]
	path = shaders/constant.frag.spv;

[Shader:constant_color]
	path = shaders/constant_color.frag.spv;

# [Image:direction_volume]
# 	format = rgba16;
# 	size = 64 64 64;

# [Image:volume_visualization]
# 	format = rgba8;

[Image:volume]
	format = r8;
	size = 64 64 64;

[Module:sphere_volume] path = modules/sphere_volume.rg;
	[DescriptorSet:sphere_volume/sphere]
		storageimages = volume:compute;

[Module:wavefront_vis] path = modules/wavefront_vis.rg;
	[DescriptorSet:wavefront_vis/init_wavefront]
		ubos = imgui/settings:compute light_view:compute;

	[DescriptorSet:wavefront_vis/step_wavefront]
		ubos          = imgui/settings:compute;
		storageimages = volume:compute;
		                

	[Pipeline:wavefront_vis/wavefront_vis]
		descriptorsets = volume_visualization;
		shaders        = wavefront_vert:vertex:main constant_color:fragment:main;

	[RenderPass:wavefront_vis/init_wavefront]
		dependencies = sphere_volume/sphere;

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
	format = r32;

[RenderPass:volume_visualization]
	pipelines  = volume_visualization wavefront_vis/wavefront_vis;
	outputs    = volume_visualization;
	depthimage = depth;
	# depth = true;
	cleardepth = 1;
	clearcolor = 0 0 0 0;

[Module:raymarcher] path = modules/raymarcher.rg;
	[DescriptorSet:raymarcher/raymarcher]
		ubos          = scene_geometry/mvp:compute;
		textures      = volume_visualization:compute;
		storageimages = imgui/output:compute
		                volume:compute
		                depth:compute;

	[RenderPass:raymarcher/raymarcher]
		dependencies    = volume_visualization;
		pretransitions  = imgui/output: shaderreadonlyoptimal -> general
						  depth: depthstencilattachment -> general;
		posttransitions = imgui/output: general -> shaderreadonlyoptimal
						  depth: general -> depthstencilattachment;

[Buffer:light_view]

[Module:imgui] path = modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = raymarcher/raymarcher;