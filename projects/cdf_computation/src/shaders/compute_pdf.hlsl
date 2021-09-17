[[vk::binding(0)]] RWTexture2D<float4> input_image;
[[vk::binding(1)]] RWTexture2D<float>  output_image;

[numthreads(64, 1, 1)]
void rgba32(uint3 GlobalInvocationID : SV_DispatchThreadID)
{
	uint idx = GlobalInvocationID.x;
	int2 size;
	input_image.GetDimensions(size.x, size.y);
	int2 coord = int2(int(idx % size.x), int(idx / size.x));

	float3 pixel = input_image[coord].rgb;
	output_image[coord] = pixel.x + pixel.y + pixel.z;
}
