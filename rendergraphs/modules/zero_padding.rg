[DescriptorSet:desc]
	storageimages  = $in_image:compute
	                 $out_image:compute;

[Pipeline:pipeline]
	type           = none;
	descriptorsets = desc;

[RenderPass:zero_pad]
	dependencies = $dependency;
	pipelines    = pipeline;
