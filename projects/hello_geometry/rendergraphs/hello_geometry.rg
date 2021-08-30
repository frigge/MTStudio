# In order to render geometry, we need at least a vertex- and fragment shader,
# these define portions of the rasterization pipeline as introduced in Lecture 02.
# You don't have to understand exactly *how* these work yet, but should be familiar
# with the concept after hearing the lecture.
# Shaders can be loaded and identified  a given name via Shader Nodes - simply provide the
# relative path as a parameter of the node as shown here.
[Shader:vert] path = shaders/hello_geometry.vert.spv;
[Shader:frag] path = shaders/hello_geometry.frag.spv;


# In order to render geometry on-screen, we need to give a well-defined description of
# its properties. In Lecture 02, you learned that this can be represented as a list of
# indices that define the topology alongside a list of vertex attributes.
# We combine this into an Asset Node, here with just one attribute.
[Asset:demo_asset]
    index_buffer = indices;
    # If we had multiple attributes instead, we could simply write a list of their names.
    attributes   = position;

# To clearly describe the attributes, we create a VertexAttribute Node that contains the
# location (the buffer) and the format (here: a 3d vector) of the attribute:
# "The position attribute is a 3-vector of 32-bit floats and located in 'vertex_position'"
[VertexAttribute:position]
    buffer = vertex_position;
    format = rgb32;

# We need to store the asset data on the GPU.
# Buffers allow us to reserve and manage a specific amount of memory on the device.
[Buffer:vertex_position]
    # We want to be able to upload our data to this buffer on the GPU.
    # For this to work, it must be both visible and marked as a transfer destination.
    hostvisible = true;
    transfer_destination = true;

[Buffer:indices]
    # We want to be able to upload data to this buffer as well, see above.
    hostvisible = true;
    transfer_destination = true;

# With our geometry assembled into an asset, we define a simple pipeline that rasterizes it using
# the shaders from above. Shaders for other stages of the pipeline as seen in lecture 02 could also
# be attached here.
[Pipeline:pipeline]
	assets         = demo_asset;
	shaders        = vert:vertex:main
	                 frag:fragment:main;

[Image:depth]
	format = d32;

# Finally, a render pass allows us to draw data from the pipeline to our output image.
[RenderPass:forward]
	pipelines  = pipeline;
	depthimage = depth;
	clearcolor = 0 0 0 0;
	cleardepth = 1;
	outputs    = imgui/output;

## Buffers for the GUI itself
[Include:imgui] path = modules/imgui.rg;
	final_pass = forward;
