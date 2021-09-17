[DescriptorSet:desc]
	storageimages = $input_image:compute
	                $output_image:compute;

[Pipeline:_]
	type           = none;
	descriptorsets = desc;

[RenderPass:upscale]
	dependencies = $dependency;
	pipelines    = _;