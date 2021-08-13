[Buffer:waveoptic_settings] hostvisible = true;
[Buffer:spectral_lights]    hostvisible = true;

[DescriptorSet:spectral_settings]
	ubos           = waveoptic_settings:all;
	storagebuffers = spectral_lights:all;
	                 