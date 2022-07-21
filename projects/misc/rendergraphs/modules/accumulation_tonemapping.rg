[Image:accumulation]
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba32;
	transfer_source              = true;

[Include:accumulation] path = xma.rg;
	[RenderPass:accumulation/compute/rp]
		dependencies = $render_after;

	[DescriptorSet:accumulation/compute/desc]
		ubos          = $common_state:compute;
		storageimages = $input_radiance:compute accumulation:compute;

[Include:tonemapping] path = tonemapping.rg;
	dependency = accumulation/compute/rp;
	input      = accumulation;
	output     = $output;

[Include:overlay] path = compute.rg;
	shaderpath = shaders/overlay.comp.spv;
	dependency = tonemapping/compute/rp;

	[DescriptorSet:overlay/desc]
		ubos          = $scene_module/vp:compute
		                $common_state:compute;
		textures      = $gbuffer/position:compute
		                $gbuffer/normal:compute;
		storageimages = $output:compute
		                $gbuffer/objectidx:compute;
