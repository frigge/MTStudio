[Buffer:albedo]      hostvisible = true;
[Buffer:specularity] hostvisible = true;
[Buffer:roughness]   hostvisible = true;

[Image:albedo_textures]   arraysize = 256;
[Image:specular_textures] arraysize = 256;

[Buffer:texture_indices] hostvisible = true;

[DescriptorSet:materials]
	storagebuffers = albedo:all
	                 specularity:all
	                 roughness:all
	                 texture_indices:all;

	textures = albedo_textures:all
	           specular_textures:all;