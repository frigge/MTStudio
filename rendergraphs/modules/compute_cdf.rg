[Module:cdf] path = compute.rg;
	[Shader:cdf/shader] path = shaders/compute_cdf.comp.spv;

	[Pipeline:cdf/pipe] pushconstants = 4; #invocation 32bit int