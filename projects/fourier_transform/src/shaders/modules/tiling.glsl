struct TileCoordinate
{
	ivec2 tile;
	ivec2 tile_local;
	int   idx;
};

TileCoordinate tiled_coord(ivec2 size, int tile_size, bool zero_padding)
{
	int idx = int(gl_GlobalInvocationID.x);

	TileCoordinate ret;

	ivec2 tile_cnt       = size / ivec2(tile_size);
	int   tile_local_idx = idx % (tile_size * tile_size);
	int   tile_idx       = idx / (tile_size * tile_size);
	ret.tile             = ivec2(tile_idx % tile_cnt.x, tile_idx / tile_cnt.x);
	ret.tile_local =
	    ivec2(tile_local_idx % tile_size, tile_local_idx / tile_size);
	ret.idx = idx;

	if (zero_padding) {
		tile_size *= 2;
		ret.idx = tile_idx * tile_size * tile_size + tile_local_idx;
	}

	return ret;
}
