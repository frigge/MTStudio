[DescriptorSet:desc]
	storagebuffers = $io_buffer;
	storageimages  = $image;

[Pipeline:pipeline]
	type           = none;
	descriptorsets = desc;

[RenderPass:fft_pass]
	dependencies = $dependency;
	pipelines     = pipeline;
