[Buffer:mvp]
	size = 192;

[Buffer:position]
[Buffer:normal]
[Buffer:uv]

[Buffer:indices]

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
	index_buffer = indices;
	attributes   = position normal uv;