[Buffer:vp]
	hostvisible         = true;
	per_swapchain_image = true;

[Buffer:common_state]
	per_swapchain_image = true;
    hostvisible         = true;

[Buffer:position] transfer_destination = true;
[Buffer:normal]   transfer_destination = true;
[Buffer:tangent]  transfer_destination = true;
[Buffer:uv]       transfer_destination = true;

[Buffer:indices] transfer_destination = true;

[Buffer:objectIdxMap]
	hostvisible = true;

[Buffer:indirect] hostvisible = true;

[Buffer:transformations]
	hostvisible = true;

[VertexAttribute:position]
	buffer = position;
	format = rgb32;

[VertexAttribute:normal]
	buffer = normal;
	format = rgb32;

[VertexAttribute:tangent]
	buffer = tangent;
	format = rgb32;

[VertexAttribute:uv]
	buffer = uv;
	format = rg32;

[Asset:scene]
	index_buffer    = indices;
	indirect_buffer = indirect;
	attributes      = position normal tangent uv;
	transformations = transformations;

[Asset:scene_no_uv]
	index_buffer    = indices;
	indirect_buffer = indirect;
	attributes      = position normal tangent;
	transformations = transformations;

[Asset:scene_pos_normal]
	index_buffer    = indices;
	indirect_buffer = indirect;
	attributes      = position normal;
	transformations = transformations;

[Asset:scene_pos_only]
	index_buffer    = indices;
	indirect_buffer = indirect;
	attributes      = position;
	transformations = transformations;

[DescriptorSet:common_state]
	ubos = vp:all
	       common_state:all;

[DescriptorSet:desc]
	storagebuffers = normal:all
	                 tangent:all
	                 uv:all
	                 indices:all;