# parameters
# in_image
# out_image
# dependency
[DescriptorSet:desc]
	storageimages  = $in_image;
	storageimages  = $out_image;

[Pipeline:pipeline]
	type           = none;
	descriptorsets = desc;

[RenderPass:zero_pad]
	dependencies = $dependency;
	pipelines     = pipeline;
