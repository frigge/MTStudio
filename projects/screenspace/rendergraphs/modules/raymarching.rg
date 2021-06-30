# Interface:
#   gbuffer
#   rays
#   hits
#   dependency

[Include:raymarcher] path = compute.rg;
	dependency = $dependency;

[Pipeline:raymarcher/pipe]
	descriptorsets = raymarcher/desc
	                 $gbuffer/gbuffer
					 $rays
					 $hits;