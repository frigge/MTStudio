#ifndef PI
#define PI 3.1415926535
#endif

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

#if !defined(FRAGMENT) && !defined(VERTEX)
int computeSeed(int i, int dimensions, ivec2 size)
{
	int idx = int(gl_GlobalInvocationID.x);
	return (i + 1) * int(size.x) * int(size.y) * dimensions + idx;
}
#endif

float randFloat(uint seed)
{
	return float(double(wang_hash(seed)) / double(~0u));
}

uint randInt(uint seed, int x1, int x2)
{
	if ((x2 - x1) < 2) return 0;
	return x1 + (wang_hash(seed) % (x2 - x1));
}

vec2 randNormal(ivec2 seed)
{
	vec2 xi = vec2(randFloat(seed.x), randFloat(seed.y));

	vec2 z = vec2(sqrt(-2.f * log(xi.x)) * cos(2.f * PI * xi.y),
	              sqrt(-2.f * log(xi.x)) * sin(2.f * PI * xi.y));

	return z;
}

const uint primes[] = {
    2,   3,   5,   7,   11,  13,  17,  19,  23,  29,  31,  37,  41,  43,
    47,  53,  59,  61,  67,  71,  73,  79,  83,  89,  97,  101, 103, 107,
    109, 113, 127, 131, 137, 139, 149, 151, 157, 163, 167, 173};

float halton(uint b, uint idx)
{
	float f = 1;
	float r = 0;

	while (idx > 0) {
		f /= b;
		r += f * (idx % b);
		idx = idx / b;
	}
	return r;
}

float haltonFloat(uint d, uint idx)
{
	return halton(primes[d], idx);
}
