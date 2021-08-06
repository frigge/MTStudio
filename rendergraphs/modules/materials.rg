[Buffer:albedo]      hostvisible = true;
[Buffer:specularity] hostvisible = true;
[Buffer:roughness]   hostvisible = true;

[Image:textures]
	size   = 4 4;
	format = rgba8;
	transfer_destination = true;

[Buffer:texture_indices]
	hostvisible = true;

[DescriptorSet:materials]
	storagebuffers = albedo:all
	                 specularity:all
	                 roughness:all
	                 texture_indices:all;

	textures = textures:all;