[Pipeline:pipe]
	type           = raytracing;
	descriptorsets = desc;
	shaders        = shader:raygen:main;

[RenderPass:rp]
	pipelines = pipe;

[Shader:shader] path = shaders/simple_raytracer.rgen.spv;
[DescriptorSet:desc]
    storageimages = imgui/output:raygen;
    ubos = settings:raygen;

[Buffer:settings]

[Include:imgui] path = ../rendergraphs/modules/imgui.rg;
	[RenderPass:imgui/imgui]
	    dependencies = rp;