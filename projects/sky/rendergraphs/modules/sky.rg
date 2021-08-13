[Image:sky]
	format               = rgba32;
	levels               = all;
	transfer_destination = true;
	transfer_source      = true;

[DescriptorSet:output_sky] textures = sky:allgraphics;

[Image:sky_out]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

[DescriptorSet:output_sky_out] textures = sky_out:allgraphics;

[Include:sky] path = modules/compute.rg;
	shaderpath = shaders/sky.comp.spv;
	dependency = $dependency;

	[Pipeline:sky/pipe]
	    descriptorsets = $scene_geometry/common_state
					   	 sky/desc
		                 $materials/materials
						 $gbuffer;
	
	[DescriptorSet:sky/desc]
		storageimages  = sky_out:compute;
		textures       = sky:compute;