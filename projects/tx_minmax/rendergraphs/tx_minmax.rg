[Image:random_tex]
    format  = r32;
    size    = 256 256;
    levels  = full;

[Module:uniform_tex_operation] path = modules/compute.rg;
    shaderpath = shaders/uniform_tex_operation.comp.spv;
    [DescriptorSet:uniform_tex_operation/desc]
        storageimages = random_tex:compute;

    [Pipeline:uniform_tex_operation/pipe]
        pushconstants = 8:compute;

[Module:imgui] path = modules/imgui.rg;
    final_pass = uniform_tex_operation/rp;
