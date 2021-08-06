# Interface:
#   gbuffer
#   geometry
#   rays
#   hits
#   dependency

[Include:comp] path = compute.rg;
	shaderpath = shaders/ssr_anyhit.comp.spv;
	dependency = $dependency;

	[DescriptorSet:comp/desc]
		storageimages = $hits:compute;

	[Pipeline:comp/pipe]
		descriptorsets = $geometry/common_state
		                 $gbuffer/gbuffer
		                 $rays
		                 comp/desc;