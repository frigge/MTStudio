[Module:scene_geometry] path = ../rendergraphs/modules/geometry.rg;

[Shader:raymarcher]
	path = shaders/raymarcher.comp.spv;

[Shader:volume_vert]
	path = shaders/volume_vert.vert.spv;

[Shader:constant]
	path = shaders/constant.frag.spv;

[DescriptorSet:volume_visualization]
	ubos = imgui/settings:vertex scene_geometry/mvp:vertex;

[Pipeline:volume_visualization]
	assets         = scene_geometry/scene;
	descriptorsets = volume_visualization;
	polygonmode    = line;
	shaders        = volume_vert:vertex:main constant:fragment:main;

[Image:volume]
	format = r8;
	size = 64 64 64;

[Module:sphere_volume] path = ../rendergraphs/modules/sphere_volume.rg;
	[DescriptorSet:sphere_volume/sphere]
		storageimages = volume:compute;
	
[Image:volume_visualization]
	format = rgba8;

[RenderPass:volume_visualization]
	pipelines  = volume_visualization;
	outputs    = volume_visualization;
	depth      = true;
	cleardepth = 1;
	clearcolor = 0 0 0 0;

[DescriptorSet:raymarcher]
	ubos          = scene_geometry/mvp:compute imgui/settings:compute;
	textures      = volume_visualization:compute;
	storageimages = imgui/output:compute volume:compute;

[Pipeline:raymarcher]
	type           = compute;
	descriptorsets = raymarcher;
	shaders        = raymarcher:compute:main;

[RenderPass:raymarcher]
	dependencies    = volume_visualization;
	pipelines       = raymarcher;
	pretransitions  = imgui/output: shaderreadonlyoptimal -> general;
	posttransitions = imgui/output: general -> shaderreadonlyoptimal;

[Module:imgui] path = ../rendergraphs/modules/imgui.rg;
	[RenderPass:imgui/imgui]
		dependencies = raymarcher;