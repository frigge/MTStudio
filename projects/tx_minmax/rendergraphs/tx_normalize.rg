# Set $image_in and $image_out to respective images
# Set $dependencies to prior rp
# Add [...]/normalize/rp to subsequent rp dependencies

[Buffer:upper_bound]
	size = 4;
	
[Buffer:lower_bound]
	size = 4;
	
[Module:texture_min] path = modules/compute.rg;
    shaderpath = shaders/uniform_tex_operation.comp.spv;

    [DescriptorSet:texture_min/desc]
        storageimages  = $image_in<0,64>:compute;
        storagebuffers = lower_bound:compute;

    [Pipeline:texture_min/pipe]
        pushconstants = 8:compute;

    [RenderPass:texture_min/rp]
        dependencies = $dependencies;

[Module:texture_max] path = modules/compute.rg;
    shaderpath = shaders/uniform_tex_operation.comp.spv;

    [DescriptorSet:texture_max/desc]
        storageimages  = $image_in<0,64>:compute;
        storagebuffers = upper_bound:compute;

    [Pipeline:texture_max/pipe]
        pushconstants = 8:compute;

    [RenderPass:texture_min/rp]
        dependencies = $dependencies;

[Module:normalize] path = modules/compute.rg;
    shaderpath = shaders/normalize_texture.comp.spv;
	dependency = texture_min/rp texture_max/rp; 

	[DescriptorSet:normalize/desc]
		textures = $image_in:compute;
		storageimages = $image_out:compute;
		storagebuffers = upper_bound:compute lower_bound:compute;
