[Buffer:mat_type]    hostvisible = true;
[Buffer:albedo]      hostvisible = true;
[Buffer:specular]    hostvisible = true;
[Buffer:roughness]   hostvisible = true;
[Buffer:metalness]   hostvisible = true;
[Buffer:occlusion]   hostvisible = true;

[Image:albedo_textures]   arraysize = 256;
[Image:specular_textures] arraysize = 256;

[Buffer:texture_indices] hostvisible = true;

[DescriptorSet:materials]
	storagebuffers = mat_type:all
	                 albedo:all
	                 specular:all
	                 roughness:all
	                 metalness:all
	                 occlusion:all
	                 texture_indices:all;
	textures = albedo_textures:all
	           specular_textures:all;