[Module:scene_geometry] path = modules/geometry.rg;

### Multi Viewport

[Buffer:viewports] hostvisible = true;
[Image:raw_image]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

# Generates a set of viewports from the one in common_state
[Module:viewport_generation] path = modules/compute.rg;
    shaderpath = shaders/viewport_generation.comp.spv;

	[Pipeline:viewport_generation/pipe]
	    descriptorsets = scene_geometry/common_state viewport_generation/desc;

    [DescriptorSet:viewport_generation/desc]
      	storagebuffers = viewports:compute;

#
[Module:gbuffer] path = modules/multi_viewport_gbuffer.rg;
    asset = scene_geometry/scene;

    [Pipeline:gbuffer/pipeline]
        descriptorsets = scene_geometry/common_state gbuffer/desc;

    [DescriptorSet:gbuffer/desc]
        storagebuffers = viewports:allgraphics;
      	storagebuffers = scene_geometry/transformations:allgraphics;

    [RenderPass:gbuffer/gbuffer]
        dependencies = viewport_generation/rp;

[Module:deferred_compute] path = modules/compute.rg;
	shaderpath = shaders/multiview_deferred.comp.spv;
	dependency = gbuffer/gbuffer;

	[Pipeline:deferred_compute/pipe]
	    descriptorsets = scene_geometry/common_state deferred_compute/desc;

	[DescriptorSet:deferred_compute/desc]
		textures       = gbuffer/normal:compute
		                 gbuffer/position:compute
		                 gbuffer/uv:compute;
		storageimages  = gbuffer/objectidx:compute raw_image:compute;
        storagebuffers = viewports:compute;


### Fourier Transform

[Buffer:io_buffer]
[Buffer:fft_copy_settings]

[Module:fft_images] path = modules/fft_images.rg;
	width  = 1024;
	height = 1024;

	[Image:fft_images/in]
		# levels               = all;
		transfer_destination = true;
		transfer_source      = true;

[Image:tmp]
	size                 = 1024 1024;
	format               = rg32;
	transfer_destination = true;

[DescriptorSet:output_tmp] textures = tmp:allgraphics;

[Module:zero_padding] path = modules/zero_padding.rg;
	dependency = deferred_compute/rp;
	in_image   = fft_images/in;
	out_image  = tmp;

[Module:copy_in] path = modules/fft_copy_image_to_buffer.rg;
	fft_input  = tmp;
	io_buffer  = io_buffer;
	dependency = zero_padding/zero_pad;
	settings   = fft_copy_settings;

[Module:fft_test] path = modules/fft_computation.rg;
	dependency = copy_in/fft_in/rp;
	io_buffer  = io_buffer;
	image      = fft_images/in;


######## Imgui output
## Buffers for the GUI itself
[Module:imgui] path = modules/imgui.rg;
	final_pass = fft_test/fft_pass;
