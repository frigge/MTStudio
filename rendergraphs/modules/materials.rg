[Buffer:albedo]      hostvisible = true;
[Buffer:specularity] hostvisible = true;
[Buffer:roughness]   hostvisible = true;

[Image:textures] transfer_destination = true;

[Buffer:texture_indices] hostvisible = true;

[DescriptorSet:materials]
	storagebuffers = albedo:all
	                 specularity:all
					 roughness:all
					 texture_indices:all;	

	textures = textures:all;