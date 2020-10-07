[Image:accumulation]
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba32;
	transfer_source              = true;

[Module:accumulation] path = xma.rg;
	[RenderPass:accumulation/compute/rp]
		dependencies = $render_after;

	[DescriptorSet:accumulation/compute/desc]
		ubos          = $common_state:compute;
		storageimages = $input_radiance:compute accumulation:compute;

[Module:tonemapping] path = tonemapping.rg;
	[RenderPass:tonemapping/compute/rp]
		dependencies = accumulation/compute/rp;

	[DescriptorSet:tonemapping/compute/desc]
		storageimages = accumulation:compute $output:compute;

[Module:overlay] path = compute.rg;
	[Shader:overlay/shader] path = shaders/overlay.comp.spv;

	[DescriptorSet:overlay/desc]
		ubos          = $scene_module/vp:compute
		                $common_state:compute;
		textures      = $gbuffer/position:compute
		                $gbuffer/normal:compute;
		storageimages = $output:compute
		                $gbuffer/objectidx:compute;

	[RenderPass:overlay/rp]
		dependencies = tonemapping/compute/rp;