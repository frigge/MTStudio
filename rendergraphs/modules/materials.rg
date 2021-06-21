[Buffer:mat_type]    hostvisible = true;
[Buffer:albedo]      hostvisible = true;
[Buffer:specular]    hostvisible = true;
[Buffer:roughness]   hostvisible = true;
[Buffer:metalness]   hostvisible = true;

[Image:textures] transfer_destination = true;

[Buffer:texture_indices] hostvisible = true;

[DescriptorSet:materials]
	storagebuffers = mat_type:all
	                 albedo:all
	                 specular:all
	                 roughness:all
	                 metalness:all
	                 texture_indices:all;
	textures = albedo_textures:all
	           specular_textures:all;
