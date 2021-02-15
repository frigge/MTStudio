######## Common resources
[Module:scene_geometry] path = modules/geometry.rg;

[Asset:hologram_scene]
	index_buffer    = scene_geometry/indices;
	indirect_buffer = scene_geometry/indirect;
	attributes      = scene_geometry/position
	                  scene_geometry/normal
					  scene_geometry/tangent
					  scene_geometry/uv;
	transformations = scene_geometry/transformations;

[Buffer:common_state] hostvisible = true;
[Buffer:lights]       hostvisible = true;

[Image:radiance]
	format                       = rgba32;
	inherit_swapchain_resolution = true;

####### Waveoptics resources
[Image:phase_accumbuffer]
	arraysize					 = 8;
	inherit_swapchain_resolution = true;
	per_swapchain_image          = false;
	format                       = rgba16;

[Module:aperture] path = modules/paintable_aperture.rg;

[Image:aperture_cx]
	size = 512 512;
	format = rg32;

[Image:aperture_cx_filtered]
	size = 512 512;
	levels = 2;
	format = rg32;

[DescriptorSet:output_aperture_cx]
	textures = aperture_cx:allgraphics;

[DescriptorSet:output_aperture_cx_filtered]
	textures = aperture_cx_filtered:allgraphics;

[Module:init] path = modules/compute.rg;
	shaderpath = shaders/ias_init.comp.spv;

	[DescriptorSet:init/desc]
		textures      = aperture/aperture:compute;
		storageimages = aperture_cx:compute;

[Module:spectral_settings] path = modules/spectral_settings.rg;

[Module:gbuffer] path = modules/gbuffer.rg;
	asset = scene_geometry/scene;

	[Pipeline:gbuffer/pipeline]
		descriptorsets = scene_geometry/common_state gbuffer/desc;

	[Pipeline:gbuffer/pipeline_jittered]
		descriptorsets = scene_geometry/common_state gbuffer/desc;

	[DescriptorSet:gbuffer/desc]
		storagebuffers = scene_geometry/transformations:allgraphics;

	[Shader:gbuffer/frag]
		path = shaders/gbuffer_no_textures.frag.spv;

[Module:deferred_compute] path = modules/compute.rg;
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

[Module:hologram_gbuffer] path = modules/gbuffer.rg;
	asset = scene_geometry/scene;

	[RenderPass:hologram_gbuffer/gbuffer]
		dependencies = deferred_compute/rp;
		depthimage   = gbuffer/depth;
		cleardepth   = load;

	[Pipeline:hologram_gbuffer/pipeline]
		descriptorsets = scene_geometry/common_state gbuffer/desc;

	[Pipeline:hologram_gbuffer/pipeline_jittered]
		descriptorsets = scene_geometry/common_state gbuffer/desc;


[Module:pbr_materials] path = modules/materials.rg;

[Module:cx_convolution] path = modules/cx_convolution.rg;
	size               = 512;
	cx                 = aperture_cx:compute;
	cx_filtered        = aperture_cx_filtered<1>;
	waveoptic_settings = spectral_settings/waveoptic_settings;
	spectral_lights    = spectral_settings/spectral_lights;
	settings           = spectral_settings/aperture_settings;
	lights             = lights;
	common_state       = common_state;

[Module:transmission_hologram] path = modules/compute.rg;
	shaderpath = shaders/transmission_hologram.comp.spv;

	[RenderPass:transmission_hologram/rp]
		dependencies = hologram_gbuffer/gbuffer
		               # aperture_cdf/cdf_v/rp
					   init/rp
					   # cx_convolution/kernel/rp
					   cx_convolution/filter/rp;

	[DescriptorSet:transmission_hologram/desc]
		ubos           = scene_geometry/vp:compute
		                 common_state:compute
		                 spectral_settings/waveoptic_settings:compute
						 cx_convolution/kernel_settings:compute;
		storagebuffers = lights:compute
		                 spectral_settings/spectral_lights:compute
						 spectral_settings/aperture_settings:compute;
		storageimages  = phase_accumbuffer:compute
		                 radiance:compute;
		textures       = gbuffer/position:compute
		                 gbuffer/normal:compute
		                 aperture_cx_filtered:compute;

######### Output
[Module:output] path = modules/accumulation_tonemapping.rg;
    render_after   = transmission_hologram/rp;
	input_radiance = radiance;
	output         = imgui/output;
	common_state   = common_state;
	gbuffer        = gbuffer;
	scene_module   = scene_geometry;

######## Imgui output
[Module:imgui] path = modules/imgui.rg;
	final_pass = output/overlay/rp;
