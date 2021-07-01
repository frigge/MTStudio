# Interface:
#   gbuffer
#   rays
#   hits
#   dependency

[Include:raymarcher] path = compute.rg;
	shaderpath = shaders/ssr.comp.spv;
	dependency = $dependency;

[Pipeline:raymarcher/pipe]
	descriptorsets = raymarcher/desc
	                 $gbuffer/gbuffer
					 $rays
					 $hits;