[Shader:cdf] path = shaders/compute_cdf.hlsl.spv;
[Module:cdf_u] path = compute.rg;
	[Pipeline:cdf_u/pipe]
		pushconstants = 4:allgraphics; #invocation 32bit int
		shaders       = cdf:compute:cdf_u;

[Module:cdf_v] path = compute.rg;
	[Pipeline:cdf_v/pipe]
		descriptorsets = cdf_u/desc;
		shaders       = cdf:compute:cdf_v;
		pushconstants = 4:allgraphics; #invocation 32bit int

	[RenderPass:cdf_v/rp]
		dependencies = cdf_u/rp;