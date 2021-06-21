# Have a look at geometry.rg!
[Include:scene_geometry] path = modules/geometry.rg;

[Shader:vert] path = shaders/blinn_phong.vert.spv;
[Shader:frag] path = shaders/blinn_phong.frag.spv;

[Image:diffuse_tx]
    transfer_destination = true;
    transfer_source      = true;
	levels = all;

[Image:specular_tx]
    transfer_destination = true;
    transfer_source      = true;
	levels               = all;

[Buffer:lights]
    hostvisible = true;

[DescriptorSet:forward_desc]
	ubos           = scene_geometry/vp:allgraphics;
	storagebuffers = scene_geometry/common_state:fragment;
	storagebuffers = scene_geometry/transformations:vertex;
	storagebuffers = lights:fragment;
	textures       = diffuse_tx:fragment
	                 specular_tx:fragment;

[Pipeline:forward_pipeline]
	assets         = scene_geometry/scene;
	descriptorsets = forward_desc;
	shaders        = vert:vertex:main
	                 frag:fragment:main;

# We're writing our depth buffer into a separate image so we can re-use it!
[Image:forward_depth]
    format = d32;
    inherit_swapchain_resolution = true;

[Image:depth] format = d32;
[RenderPass:forward]
	pipelines  = forward_pipeline;
	depthimage = depth;
	clearcolor = 0 0 0 0;
	cleardepth = 1;
	outputs    = imgui/output;
	depthimage = forward_depth;

# Just as with geometry.rg we've got a small module we can include which
# contains that all we need for a compute pass.
# Have a look at the file included here!
[Include:ground_plane] path = modules/compute.rg;
# A property <name> of this Include will replace the string $<name> in the
# included file.
    shaderpath = shaders/ground_plane.comp.spv;
    dependency = forward;

    [DescriptorSet:ground_plane/desc]
       	ubos            = scene_geometry/vp:compute;
       	textures        = forward_depth:compute;
       	storageimages   = imgui/output:compute;

######## Imgui output
[Include:imgui] path = modules/imgui.rg;
	final_pass = ground_plane/rp;
