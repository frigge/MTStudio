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
