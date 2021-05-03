[Include:paintable] path = modules/paintable_aperture.rg;

[Image:paintable/img]
	format          = r32;
	levels          = all;
	transfer_source = true;

[Image:img_wavelet]
	size   = 1024 1024;
	format = rgba32;
	levels = all;

[DescriptorSet:output_img_wavelet]
	textures = img_wavelet:allgraphics;

[Include:wavelet] path = modules/wavelet_transform.rg;
	input  = paintable/img;
	output = img_wavelet;

	[DescriptorSet:wavelet/wavelet/desc]
		textures      = paintable/img:compute;
		storageimages = img_wavelet<0,10>:compute;


#TODO inverse wavelet transform

######## Imgui output
[Include:imgui] path = modules/imgui.rg;
	final_pass = wavelet/wavelet/rp;
