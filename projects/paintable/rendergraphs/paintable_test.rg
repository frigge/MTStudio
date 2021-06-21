[Image:aperture]
	size                 = 1024 1024;
	format               = r32;
	transfer_destination = true;

[DescriptorSet:aperture]
	textures = aperture:allgraphics;

[DescriptorSet:output_aperture]
	textures = aperture:allgraphics;

[Include:imgui] path = modules/imgui.rg;

