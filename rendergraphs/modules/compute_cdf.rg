[Module:cdf_u] path = compute.rg;
	[Shader:cdf_u/shader] path = shaders/compute_cdf_u.comp.spv;
	[Pipeline:cdf_u/pipe]
		pushconstants = 4:compute; #invocation 32bit int
		shaders       = cdf_u/shader:compute:main;

[Module:cdf_v] path = compute.rg;
	[Shader:cdf_v/shader] path = shaders/compute_cdf_v.comp.spv;
	[Pipeline:cdf_v/pipe]
		descriptorsets = cdf_u/desc;
		shaders       = cdf_v/shader:compute:main;
		pushconstants = 4:compute; #invocation 32bit int

	[RenderPass:cdf_v/rp]
		dependencies = cdf_u/rp;