# Set $image_in, $buffer_image and $image_out to respective images
# Set $dependency to prior rp
# Add [...]/normalize/rp to subsequent rp dependencies


[Include:texture_eval] path = modules/compute.rg;
    shaderpath = shaders/uniform_tex_operation.comp.spv;

    [DescriptorSet:texture_eval/desc]
        storageimages  = $buffer_image<0,16>:compute;
# Used host-side to resolve the $image_in alias.
        textures       = $image_in:compute;

    [Pipeline:texture_eval/pipe]
        pushconstants = 8:compute;

    [RenderPass:texture_eval/rp]
        dependencies = $dependency;

[Include:normalize] path = modules/compute.rg;
    shaderpath = shaders/normalize_texture.comp.spv;
	dependency = texture_eval/rp;

	[DescriptorSet:normalize/desc]
		textures      = $buffer_image:compute;
        storageimages = $image_out:compute;

