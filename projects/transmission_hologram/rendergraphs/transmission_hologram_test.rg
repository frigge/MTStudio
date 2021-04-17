######################################### Common Resources
[Include:scene_geometry] path = modules/geometry.rg;

[Buffer:common_state] hostvisible = true;
[Buffer:lights]       hostvisible = true;

[Image:radiance]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

################################################ End Common Resources

[Include:aperture_to_cx] path = modules/compute.rg;
	shaderpath = shaders/ias_init.comp.spv;

	[DescriptorSet:aperture_to_cx/desc]
		textures      = aperture/aperture:compute;
		storageimages = aperture_cx:compute;

[Include:spectral_settings] path = modules/spectral_settings.rg;

################################################ deferred rendering for all the basic objects
[Include:pbr_materials] path = modules/materials.rg;

[Include:gbuffer] path = modules/gbuffer.rg;
	asset = scene_geometry/scene;

	[Pipeline:gbuffer/pipeline]
		descriptorsets = scene_geometry/common_state
		                 pbr_materials/materials
						 gbuffer/desc;

	[DescriptorSet:gbuffer/desc]
		storagebuffers = scene_geometry/transformations:allgraphics;

	[Shader:gbuffer/vert]
		path = shaders/gbuffer_jittered.vert.spv;

	[Shader:gbuffer/frag]
		path = shaders/gbuffer_no_textures.frag.spv;

[Include:deferred_compute] path = modules/compute.rg;
	shaderpath = shaders/pbr_deferred.comp.spv;
	dependency = gbuffer/gbuffer;

	[Pipeline:deferred_compute/pipe]
	    descriptorsets = scene_geometry/common_state
		                 pbr_materials/materials
						 gbuffer/gbuffer
						 deferred_compute/desc;

	[DescriptorSet:deferred_compute/desc]
		storageimages  = radiance:compute;
		storagebuffers = lights:compute;

################################################### separate pass for the hologram
####### Waveoptics Resources
[Include:hologram_geometry] path = modules/geometry.rg;
	[Asset:hologram_geometry/scene]
		index_buffer    = scene_geometry/indices;
		attributes      = scene_geometry/position
						scene_geometry/normal
						scene_geometry/tangent
						scene_geometry/uv;

[Image:phase_accumbuffer]
	arraysize					 = 8;
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba16;

[Include:aperture] path = modules/paintable_aperture.rg;
	[Image:aperture/aperture]
		size            = 4096 4096;
		transfer_source = true;

[Image:aperture_cx]
	size = 4096 4096;
	format = rg32;

[Image:aperture_cx_filtered]
	size = 2048 2048;
	format = rg32;

[DescriptorSet:output_aperture_cx]
	textures = aperture_cx:allgraphics;

[DescriptorSet:output_aperture_cx_filtered]
	textures = aperture_cx_filtered:allgraphics;
###### End Waveoptics Resources

[Image:debug]
	size   = 1024 1024;
	format = rgba32;

[DescriptorSet:debug]
	storageimages = debug:compute;

[DescriptorSet:output_debug]
	textures = debug:allgraphics;

[Include:cx_convolution] path = modules/cx_convolution.rg;
	dependency         = aperture_to_cx/rp;
	size               = 4096;
	cx                 = aperture_cx;
	cx_filtered        = aperture_cx_filtered;
	waveoptic_settings = spectral_settings/waveoptic_settings;
	spectral_lights    = spectral_settings/spectral_lights;
	settings           = spectral_settings/aperture_settings;
	lights             = lights;
	common_state       = common_state;

	[Pipeline:cx_convolution/kernel/pipe]
		descriptorsets = cx_convolution/kernel/desc debug;

[Include:hologram_gbuffer] path = modules/gbuffer.rg;
	asset = hologram_geometry/scene;

	[RenderPass:hologram_gbuffer/gbuffer]
		dependencies = deferred_compute/rp;
		depthimage   = gbuffer/depth;
		cleardepth   = load;

	[DescriptorSet:hologram_gbuffer/desc]
		storagebuffers = hologram_geometry/transformations:allgraphics;

	[Shader:hologram_gbuffer/vert]
		path = shaders/gbuffer_jittered.vert.spv;

	[Shader:hologram_gbuffer/frag]
		path = shaders/gbuffer_no_textures.frag.spv;

	[Pipeline:hologram_gbuffer/pipeline]
		descriptorsets = scene_geometry/common_state
		                 pbr_materials/materials
						 hologram_gbuffer/desc;

[Include:transmission_hologram] path = modules/compute.rg;
	shaderpath = shaders/transmission_hologram.comp.spv;

	[Pipeline:transmission_hologram/pipe]
	    descriptorsets = scene_geometry/common_state
						 hologram_gbuffer/gbuffer
						 transmission_hologram/desc;

	[RenderPass:transmission_hologram/rp]
		dependencies = hologram_gbuffer/gbuffer
		               # aperture_cdf/cdf_v/rp
					   cx_convolution/kernel/rp;
					   # cx_convolution/upsample/rp;

	[DescriptorSet:transmission_hologram/desc]
		ubos           = spectral_settings/waveoptic_settings:compute
						 cx_convolution/kernel_settings:compute;
		storagebuffers = lights:compute
		                 spectral_settings/spectral_lights:compute
						 spectral_settings/aperture_settings:compute;
		storageimages  = phase_accumbuffer:compute
		                 radiance:compute;
		textures       = aperture_cx_filtered:compute;

######### Output
[Include:output] path = modules/accumulation_tonemapping.rg;
    render_after   = transmission_hologram/rp;
	input_radiance = radiance;
	output         = imgui/output;
	common_state   = common_state;
	gbuffer        = gbuffer;
	scene_module   = scene_geometry;

######## Imgui output
[Include:imgui] path = modules/imgui.rg;
	final_pass = output/overlay/rp;
