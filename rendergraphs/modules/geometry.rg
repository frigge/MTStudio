[Buffer:vp]

[Buffer:position]
[Buffer:normal]
[Buffer:uv]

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

[VertexAttribute:uv]
	buffer = uv;
	format = rg32;

[Asset:scene]
	index_buffer    = indices;
	attributes      = position normal uv;
	transformations = transformations;

[Asset:scene_no_uv]
	index_buffer    = indices;
	attributes      = position normal;
	transformations = transformations;

[Asset:scene_pos_only]
	index_buffer    = indices;
	attributes      = position;
	transformations = transformations;