[Include:sky_cdf_images] path = modules/cdf_images.rg;

[Include:sky_pdf] path = modules/compute.rg;
	shaderpath = shaders/compute_pdf.hlsl.spv;

	[Pipeline:sky_pdf/pipe]
		shaders = sky_pdf/shader:compute:rgba32;

	[DescriptorSet:sky_pdf/desc]
		storageimages = sky:compute
		                sky_cdf_images/pdf:compute;

[Include:sky_cdf] path = modules/compute_cdf.rg;
	pdf_image     = sky_cdf_images/pdf;
	cdf_image     = sky_cdf_images/cdf;
	tmp_cdf_image = sky_cdf_images/cdf_tmp;

	[RenderPass:sky_cdf/cdf_u/rp]
		dependencies = sky_pdf/rp;

######### Output
## averages input_radiance in a separate image ,applies a local
## tonemapping to it and adds an overlay (for selection highlighting).
[Include:output] path = modules/accumulation_tonemapping.rg;
    render_after   = aperture_diffraction/rp;
	input_radiance = radiance;
	output         = imgui/output;
	common_state   = common_state;
	gbuffer        = gbuffer;
	scene_module   = scene_geometry;

######## Imgui output
## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	final_pass = output/overlay/rp;
