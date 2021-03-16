[Module:rays]    path = modules/rt_rays.rg;
[Module:gbuffer] path = modules/multi_viewport_gbuffer.rg;
	asset = scene_geometry/scene;
	rays  = rays;

	[Pipeline:gbuffer/pipeline]
	    descriptorsets = $scene_geometry/common_state
						 gbuffer/desc;

    [DescriptorSet:gbuffer/desc]
        storagebuffers = gbuffer/viewports:allgraphics
      	                 scene_geometry/transformations:allgraphics;

[Module:speckle] path = modules/compute.rg;
	shaderpath = shaders/hologram_speckle_accumulation.comp.spv;
	dependency = gbuffer/gbuffer;

	[DescriptorSet:speckle/desc]
		ubos           = $scene_geometry/vp:compute #0
		                 $common_state:compute
		                 $spectral_settings/waveoptic_settings:compute;
		storagebuffers = $lights:compute
		                 $spectral_settings/spectral_lights:compute
						 $spectral_settings/aperture_settings:compute; #5
		textures	   = gbuffer/position:compute
		                 gbuffer/normal:compute; # 7
		storageimages  = $speckle_accumulation:compute; # 8