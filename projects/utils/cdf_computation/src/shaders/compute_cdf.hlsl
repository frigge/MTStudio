[[vk::binding(0)]] RWTexture2D<float> input_image;
[[vk::binding(1)]] RWTexture2D<float> output_image;

struct PushConstant
{
	int invocation;
};

[[vk::push_constant]] ConstantBuffer<PushConstant> p1;

[numthreads(64, 1, 1)]
void cdf_u(uint3 GlobalInvocationID : SV_DispatchThreadID)
{
	uint idx = GlobalInvocationID.x;
	int2 size;
	input_image.GetDimensions(size.x, size.y);
	int dist = 1 << p1.invocation;
	int2 coord = int2(int(idx % size.x), int(idx / size.x));

	if (idx >= size.x * (size.y - 1) || (coord.x - dist) < 0) return;

	float value = input_image[coord];
	float neighbour_value =
	    input_image[int2(coord.x - dist, coord.y)].r;
	output_image[coord] = value + neighbour_value;
}

[[vk::push_constant]] ConstantBuffer<PushConstant> p2;

[numthreads(64, 1, 1)]
void cdf_v(uint3 GlobalInvocationID : SV_DispatchThreadID)
{
	uint idx = GlobalInvocationID.x;
	int2 size;
	input_image.GetDimensions(size.x, size.y);
	if (idx > size.x) return;

	int dist = 1 << p2.invocation;

	int2 coord = int2(idx, size.y - 1);
	if (idx - dist < 0) {
		if (dist == 1) {
			output_image[coord] = input_image[int2(size.x - 1, idx)];
		}
		return;
	}

	float value           = 0;
	float neighbour_value = 0;

	if (dist == 1) {
		value = input_image[int2(size.x - 1, idx)];
		neighbour_value = input_image[int2(size.x - 1, idx - dist)];
	} else {
		value           = input_image[coord];
		neighbour_value = input_image[int2(coord.x - dist, coord.y)];
	}
	// output_image[coord] = value + neighbour_value;
	output_image[coord] = 1.;
}
