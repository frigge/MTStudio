# Have a look at geometry.rg!
[Include:scene_geometry] path = modules/geometry.rg;

[Shader:vert] path = shaders/hello_culling.vert.spv;
[Shader:frag] path = shaders/hello_culling.frag.spv;


# This buffer is going to contain the bounding boxes of our objects,
# each in their local object space.
[Buffer:bounding_boxes]
    hostvisible = true;

[Buffer:second_camera]
	hostvisible         = true;
	per_swapchain_image = true;
	size                = 128;

# Just as with geometry.rg we've got a small module we can include which
# contains that all we need for a compute pass.
# Have a look at the file included here!
[Include:culling] path = modules/compute.rg;

# A property <name> of this Include will replace the string $<name> in the
# included file.
    shaderpath = shaders/frustrum_culling.comp.spv;

# These are the parameters we'll be able to use in our compute pass:
#  - our second camera's view- and projection matrices
#  - the model matrix of each object
#  - the indirect draw buffer (see vkDrawIndexedIndirect)
#  - a buffer containing the bounding box of each object
# Note that since we're using this descriptor set with a compute shader,
# the access mask (:compute) is different this time!

# EXERCISE_TODO: Add the two missing storagebuffers here!
#                Both the indirect buffer and the one containing the
#                bounding boxes have yet to be added.
#                The indirect buffer is prepared by the object_loading
#                module, have another look at geometry.rg!
    [DescriptorSet:culling/desc]
       	ubos           = second_camera:compute;
     	storagebuffers = scene_geometry/transformations:compute;
        # delete this ==>
        storagebuffers = bounding_boxes:compute
                         scene_geometry/indirect:compute;
        # <==

[DescriptorSet:forward_desc]
	ubos           = scene_geometry/vp:allgraphics
                     second_camera:allgraphics;
	storagebuffers = scene_geometry/transformations:allgraphics;

[Pipeline:forward_pipeline]
	assets         = scene_geometry/scene;
	descriptorsets = forward_desc;
	shaders        = vert:vertex:main
	                 frag:fragment:main;

[RenderPass:forward]
	pipelines  = forward_pipeline;
	depth      = true;
	clearcolor = 0 0 0 1;
	cleardepth = 1;
	outputs    = imgui/output;
# A RenderPass can depend on another RenderPass to ensure that it is run
# after it in each specific frame.
# This can be configured via the 'dependencies' property, which defines
# a list of renderpasses to be executed beforehand.

# EXERCISE_TODO: We have to make sure that our culling compute pass
#                is executed before the main render pass each frame!
#                Set the appropriate dependencies here.
#                If you're struggling to find the correct render pass,
#                have another look at the compute.rg module.
# delete this ==>
	dependencies = culling/rp;
# <==

######## Imgui output
[Include:imgui] path = modules/imgui.rg;
	final_pass = forward;
