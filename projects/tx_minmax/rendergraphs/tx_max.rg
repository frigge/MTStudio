[Module:texture_max] path = modules/compute.rg;
    shaderpath = shaders/uniform_tex_operation.comp.spv;
    [DescriptorSet:texture_max/desc]
        storageimages  = $image_in<0,64>:compute;
        storagebuffers = $buffer_out:compute;

    [Pipeline:texture_max/pipe]
        pushconstants = 8:compute;