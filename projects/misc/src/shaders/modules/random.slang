module random;

#ifndef PI
#define PI 3.1415926535
#endif

public uint xorshift32(uint x)
{
	x += 1;  // xorshift(0) == 0
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	return x;
}

public uint wang_hash(uint seed)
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

// #if !defined(FRAGMENT) && !defined(VERTEX) &&!defined(RAYTRACING)
#ifdef COMPUTE
public uint computeSeed(uint i, uint dimensions, int2 size)
{
	uint idx = gl_GlobalInvocationID.x;
	return dimensions * (uint(size.x) * uint(size.y) * i + idx);
}
#endif

public float randFloat(uint seed)
{
	return float(float(wang_hash(seed + 1)) / float(~0u));
}

public float2 randFloat2(uint2 seed)
{
	return float2(randFloat(seed.x + wang_hash(seed.y)), randFloat(wang_hash(seed.x) + seed.y));
}

public float3 randFloat3(uint3 seed)
{
	return float3(randFloat2(seed.xy),
				randFloat(seed.z));
}

public float3 randColor(uint seed)
{
	return float3(randFloat(seed), randFloat(wang_hash(seed)), randFloat(wang_hash(seed) + seed));
}

public float3 randColor(uint2 seed)
{
	return randColor(seed.x + wang_hash(seed.y));
}

public uint randInt(uint seed, int x1, int x2)
{
	if ((x2 - x1) < 2) return 0;
	return x1 + (wang_hash(seed) % (x2 - x1));
}

public float2 randNormal(float2 xi)
{
	float2 z = float2(sqrt(-2.f * log(xi.x)) * cos(2.f * PI * xi.y),
	              sqrt(-2.f * log(xi.x)) * sin(2.f * PI * xi.y));

	return z;
}

public float2 randNormal(int2 seed)
{
	return randNormal(float2(randFloat(seed.x), randFloat(seed.y)));
}

static const uint primes[] = {
    2,   3,   5,   7,   11,  13,  17,  19,  23,  29,  31,  37,  41,  43,
    47,  53,  59,  61,  67,  71,  73,  79,  83,  89,  97,  101, 103, 107,
    109, 113, 127, 131, 137, 139, 149, 151, 157, 163, 167, 173};

public float halton(uint b, uint idx)
{
	float f = 1;
	float r = 0;

	do {
		f /= b;
		r += f * (idx % b);
		idx = idx / b;
	} while (idx > b);
	return r;
}

public float haltonFloat(uint d, uint idx)
{
	return halton(primes[d], idx + 1);
}

public float fade(float t)
{
	return t * t * t * (t * (t * 6.f - 15.f) + 10.f);
}

public float perlin(float2 uv, int2 n)
{
    float2 fsuv = uv * float2(n);
    int2 prev = int2(fsuv);
    int2 nex = prev + int2(1);
    int2 tl = int2(prev.x, prev.y);
    int2 tr = int2(nex.x, prev.y);
    int2 bl = int2(prev.x, nex.y);
    int2 br = int2(nex.x, nex.y);

    float2 ftl = float2(tl);
    float2 ftr = float2(tr);
    float2 fbl = float2(bl);
    float2 fbr = float2(br);

    float2 dtl = fsuv - ftl;
    float2 dtr = fsuv - ftr;
    float2 dbl = fsuv - fbl;
    float2 dbr = fsuv - fbr;

	nex = int2(prev + int2(1) % n);
    tl = int2(prev.x, prev.y);
    tr = int2(nex.x, prev.y);
    bl = int2(prev.x, nex.y);
    br = int2(nex.x, nex.y);

    float dottl = dot(dtl, normalize((randFloat2(tl) * 2.f) - float2(1)));
    float dottr = dot(dtr, normalize((randFloat2(tr) * 2.f) - float2(1)));
    float dotbl = dot(dbl, normalize((randFloat2(bl) * 2.f) - float2(1)));
    float dotbr = dot(dbr, normalize((randFloat2(br) * 2.f) - float2(1)));

    float2 w = float2(fade(dtl.x), fade(dtl.y));
    // float2 w = dtl;

    float ix0 = lerp(dottl, dottr, w.x);
    float ix1 = lerp(dotbl, dotbr, w.x);

    float ret = lerp(ix0, ix1, w.y);
	// ret = dotbr;
    return (ret + 1.f) * 0.5f;
	// float2 rand = randFloat2(br);
	// return rand.x * rand.y;
	// return (tl.x + 1.f) * (tl.y + 1.f);
}

public float turbulence(float2 uv, int2 n, int octaves)
{
	float ret = 0.f;
	float sum_weights = 0;
	for (int i = 0; i < octaves; ++i) {
		int scale = 1 << i;
		float weight = 1.f / float(scale);
		sum_weights += weight;
		ret += perlin(uv, n * scale) * weight;
	}
	ret /= sum_weights;
	return ret;
}
