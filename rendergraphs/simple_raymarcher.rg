[Module:scene_geometry] path = modules/geometry.rg;

[Shader:volume_vert]
	path = shaders/volume_vert.vert.spv;

[Shader:constant]
	path = shaders/constant.frag.spv;

[Image:volume]
	format = r8;
	size = 64 64 64;

[Module:sphere_volume] path = modules/sphere_volume.rg;
	[DescriptorSet:sphere_volume/sphere]
		storageimages = volume:compute;
	
[Image:volume_visualization]
	format = rgba8;

[DescriptorSet:volume_visualization]
	ubos = scene_geometry/mvp:vertex;

[Pipeline:volume_visualization]
	assets         = scene_geometry/scene_no_uv;
	descriptorsets = volume_visualization;
	polygonmode    = line;
	shaders        = volume_vert:vertex:main constant:fragment:main;

[RenderPass:volume_visualization]
	pipelines  = volume_visualization;
	outputs    = volume_visualization;
	depth      = true;
	cleardepth = 1;
	clearcolor = 0 0 0 0;

[Module:raymarcher] path = modules/raymarcher.rg;
	[DescriptorSet:raymarcher/raymarcher]
		ubos          = scene_geometry/mvp:compute;
		textures      = volume_visualization:compute;
		storageimages = imgui/output:compute volume:compute;

	[RenderPass:raymarcher/raymarcher]
		dependencies    = volume_visualization;
		pretransitions  = imgui/output: shaderreadonlyoptimal -> general;
		posttransitions = imgui/output: general -> shaderreadonlyoptimal;

[Module:imgui] path = modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = raymarcher/raymarcher;