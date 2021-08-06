struct TileCoordinate
{
	ivec2 tile;
	ivec2 tile_local;
	int   idx;
};

ivec2 tile_local_to_global(ivec2 tile, ivec2 tile_local, ivec2 tile_size)
{
	return tile * tile_size + tile_local;
}

TileCoordinate tiled_coord(int idx, ivec2 size, int tile_size, bool zero_padding)
{
	ivec2 coord = ivec2(idx % size.x, idx / size.x);
	ivec2 tile_cnt = size / ivec2(tile_size);
	TileCoordinate ret;
	ret.tile = coord / ivec2(tile_size);
	ret.tile_local = coord % ivec2(tile_size);

	int ts = tile_size;
	if (zero_padding) {
		ts *= 2;
	}
	ret.idx = ret.tile.y * (ts * ts * tile_cnt.x) +
	          ret.tile.x * (ts * ts) +
	          ret.tile_local.y * ts + ret.tile_local.x;
	return ret;
}
