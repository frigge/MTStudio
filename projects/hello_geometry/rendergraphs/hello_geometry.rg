# In order to render geometry, we need at least a vertex- and fragment shader.
# More details on this later on.
[Shader:vert] path = shaders/hello_geometry.vert.spv;
[Shader:frag] path = shaders/hello_geometry.frag.spv;

# Our geometry data consists - for now - solely of the vertex positions.
[Buffer:vertices]
    hostvisible = true;
    transfer_destination = true;

# To define the topology, we make use of an index buffer.
[Buffer:indices]
    hostvisible = true;
    transfer_destination = true;

# We have to offer Vulkan some details about our vertex attributes:
# "The vertex position is a 3-vector of 32-bit floats and located in 'vertices'"
[VertexAttribute:position]
    buffer = vertices;
    format = rgb32;

# Assemble the geometry components: Where are the indices and which attributes are there?
[Asset:triangle]
    index_buffer = indices;
    attributes   = position;

# With our geometry assembled into an asset, we define a pipeline that draws it using the simple shaders from above.
[Pipeline:pipeline]
	assets         = triangle;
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
