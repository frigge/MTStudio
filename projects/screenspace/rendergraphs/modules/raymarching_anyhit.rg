# Interface:
#   gbuffer
#   rays
#   hits
#   dependency

[Include:raymarcher] path = compute.rg;
	shaderpath = shaders/ssr.comp.spv;
	dependency = $dependency;

	[DescriptorSet:raymarcher/desc]
		storageimages = $hits:compute;

	[Pipeline:raymarcher/pipe]
		descriptorsets = raymarcher/desc
						$gbuffer/gbuffer
						raymarcher/desc
						$rays;