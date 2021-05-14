# Have a look at geometry.rg!
[Include:scene_geometry] path = modules/geometry.rg;

[Shader:vert] path = shaders/hello_culling.vert.spv;
[Shader:frag] path = shaders/hello_culling.frag.spv;

# The actual culling operation is going to be performed on the GPU!
# We're making use of so-called compute shaders for this.
[Shader:cull] path = shaders/frustrum_culling.comp.spv;

# This buffer is going to contain the bounding boxes of our objects, each in their local object space.
[Buffer:bounding_boxes]
    hostvisible = true;

[Buffer:ndc_camera]
	hostvisible         = true;
	per_swapchain_image = true;
	size                = 128;

# These are the parameters we'll be able to use in our compute pass:
#  - our second camera's view- and projection matrices
#  - the model matrix for each object
#  - the indirect draw buffer (see vkDrawIndexedIndirect)
#  - a buffer containing the bounding box of each object
[DescriptorSet:culling_desc]
   	ubos           = ndc_camera:compute;
	storagebuffers = scene_geometry/transformations:compute
                     scene_geometry/indirect:compute
                     bounding_boxes:compute;

[Pipeline:culling_pipeline]
	type           = compute;
	descriptorsets = culling_desc;
	shaders        = cull:compute:main;

[RenderPass:culling]
    pipelines   = culling_pipeline;



[DescriptorSet:forward_desc]
	ubos           = scene_geometry/vp:allgraphics
                     ndc_camera:allgraphics;
	storagebuffers = scene_geometry/transformations:allgraphics;

[Pipeline:forward_pipeline]
	assets         = scene_geometry/scene;
	descriptorsets = forward_desc;
	shaders        = vert:vertex:main
	                 frag:fragment:main;
	pushconstants = 4:vertex;

[RenderPass:forward]
	pipelines  = forward_pipeline;
	depth      = true;
	clearcolor = 0 0 0 1;
	cleardepth = 1;
	outputs    = imgui/output;
	dependencies = culling;

######## Imgui output
[Include:imgui] path = modules/imgui.rg;
	final_pass = forward;
