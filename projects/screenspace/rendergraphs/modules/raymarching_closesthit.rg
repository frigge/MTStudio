# Interface:
#   gbuffer
#   geometry
#   rays
#   hits
#   dependency

[Include:comp] path = compute.rg;
	shaderpath = shaders/ssr_closesthit.comp.spv;
	dependency = $dependency;

	[Pipeline:comp/pipe]
		descriptorsets = $geometry/common_state
		                 $gbuffer
		                 $rays
		                 $hits;