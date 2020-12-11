[Buffer:vp]
	hostvisible = true;

[Buffer:position] transfer_destination = true;
[Buffer:normal]   transfer_destination = true;
[Buffer:tangent]  transfer_destination = true;
[Buffer:uv]       transfer_destination = true;

[Buffer:objectIdxMap]

[Buffer:indices]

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
	attributes      = position normal tangent uv;
	transformations = transformations;

[Asset:scene_no_uv]
	index_buffer    = indices;
	attributes      = position normal tangent;
	transformations = transformations;

[Asset:scene_no_tangent_no_uv]
	index_buffer    = indices;
	attributes      = position normal;
	transformations = transformations;

[Asset:scene_pos_only]
	index_buffer    = indices;
	attributes      = position;
	transformations = transformations;
