[Include:scene_geometry] path = modules/geometry.rg;
[Include:hits]           path = modules/hits.rg;
[Include:pbr_materials]  path = modules/materials.rg;
[Buffer:lights]          hostvisible = true;
[DescriptorSet:lights]   storagebuffers = lights:all;