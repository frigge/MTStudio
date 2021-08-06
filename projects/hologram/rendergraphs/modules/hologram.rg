[Include:rays] path = modules/rt_rays.rg;
[Include:hits] path = modules/hits.rg;
[Include:gbuffer] path = modules/multi_viewport_gbuffer.rg;
	asset = scene_geometry/scene;
	rays  = rays;
	hits  = hits;

	[Pipeline:gbuffer/pipeline]
	    descriptorsets = $scene_geometry/common_state
						 gbuffer/desc;

    [DescriptorSet:gbuffer/desc]
        storagebuffers = gbuffer/viewports:allgraphics
      	                 scene_geometry/transformations:allgraphics;

	[Image:hits/normal]   format = rgba32;
	[Image:hits/position] format = rgba32;

#TODO could be cleaned up as well
[Include:speckle] path = modules/compute.rg;
	shaderpath = shaders/hologram_speckle_accumulation.comp.spv;
	dependency = gbuffer/gbuffer;

	[DescriptorSet:speckle/desc]
		ubos           = $scene_geometry/vp:compute #0
		                 $common_state:compute
		                 $spectral_settings/waveoptic_settings:compute;
		storagebuffers = $lights:compute
		                 $spectral_settings/spectral_lights:compute
						 $spectral_settings/aperture_settings:compute; #5
		textures	   = hits/position:compute
		                 hits/normal:compute; # 7
		storageimages  = $speckle_accumulation:compute; # 8