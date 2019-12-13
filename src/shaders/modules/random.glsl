int xorshift32(int x)
{
	x += 1;  // xorshift(0) == 0
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	return x;
}

uint wang_hash(uint seed)
{
        seed = (seed ^ 61) ^ (seed >> 16);
        seed *= 9;
        seed = seed ^ (seed >> 4);
        seed *= 0x27d4eb2d;
        seed = seed ^ (seed >> 15);
        return seed;
 }

// long int xorshift64(long int x)
// {
// 	x += 1;  // xorshift(0) == 0
// 	x ^= x << 13;
// 	x ^= x >> 7;
// 	x ^= x << 17;
// 	return x;
// }

float randFloat(uint seed)
{
	return float(double(wang_hash(seed)) / double(~0u));
}

uint randInt(uint seed, int x1, int x2)
{
	return x1 + (wang_hash(seed) % (x2 - x1));
}
