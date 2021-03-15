[Image:random_tex]
    format  = r32;
    size    = 256 256;
    levels  = full;
    per_swapchain_image = true;

[Module:uniform_tex_operation] path = modules/compute.rg;
    shaderpath = shaders/uniform_tex_operation.comp.spv;
    [DescriptorSet:uniform_tex_operation/desc]
        storageimages = random_tex<0,8>:compute;

    [Pipeline:uniform_tex_operation/pipe]
        pushconstants = 8:compute;

[DescriptorSet:output_random]
	textures = random_tex:compute;

[DescriptorSet:output_result]
	textures = random_tex<7>:compute;

[Module:imgui] path = modules/imgui.rg;
    final_pass = uniform_tex_operation/rp;
