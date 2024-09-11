#ifndef RANDOM_MODULE
#define RANDOM_MODULE

#ifndef PI
#define PI 3.1415926535
#endif

uint xorshift32(uint x)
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

// #if !defined(FRAGMENT) && !defined(VERTEX) &&!defined(RAYTRACING)
#ifdef COMPUTE
uint computeSeed(uint i, uint dimensions, ivec2 size)
{
	uint idx = gl_GlobalInvocationID.x;
	return dimensions * (uint(size.x) * uint(size.y) * i + idx);
}
#endif

float randFloat(uint seed)
{
	return float(float(wang_hash(seed + 1)) / float(~0u));
}

vec2 randFloat2(uvec2 seed)
{
	return vec2(randFloat(seed.x + wang_hash(seed.y)), randFloat(wang_hash(seed.x) + seed.y));
}

vec3 randFloat3(uvec3 seed)
{
	return vec3(randFloat2(seed.xy),
				randFloat(seed.z));
}

vec3 randColor(uint seed)
{
	return vec3(randFloat(seed), randFloat(wang_hash(seed)), randFloat(wang_hash(seed) + seed));
}

vec3 randColor(uvec2 seed)
{
	return randColor(seed.x + wang_hash(seed.y));
}

uint randInt(uint seed, int x1, int x2)
{
	if ((x2 - x1) < 2) return 0;
	return x1 + (wang_hash(seed) % (x2 - x1));
}

vec2 randNormal(vec2 xi)
{
	vec2 z = vec2(sqrt(-2.f * log(xi.x)) * cos(2.f * PI * xi.y),
	              sqrt(-2.f * log(xi.x)) * sin(2.f * PI * xi.y));

	return z;
}

vec2 randNormal(ivec2 seed)
{
	return randNormal(vec2(randFloat(seed.x), randFloat(seed.y)));
}

const uint primes[] = {
    2,   3,   5,   7,   11,  13,  17,  19,  23,  29,  31,  37,  41,  43,
    47,  53,  59,  61,  67,  71,  73,  79,  83,  89,  97,  101, 103, 107,
    109, 113, 127, 131, 137, 139, 149, 151, 157, 163, 167, 173};

float halton(uint b, uint idx)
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

float haltonFloat(uint d, uint idx)
{
	return halton(primes[d], idx + 1);
}

float fade(float t)
{
	return t * t * t * (t * (t * 6.f - 15.f) + 10.f);
}

float perlin(vec2 uv, ivec2 n)
{
    vec2 fsuv = uv * vec2(n);
    ivec2 prev = ivec2(fsuv);
    ivec2 nex = prev + ivec2(1);
    ivec2 tl = ivec2(prev.x, prev.y);
    ivec2 tr = ivec2(nex.x, prev.y);
    ivec2 bl = ivec2(prev.x, nex.y);
    ivec2 br = ivec2(nex.x, nex.y);

    vec2 ftl = vec2(tl);
    vec2 ftr = vec2(tr);
    vec2 fbl = vec2(bl);
    vec2 fbr = vec2(br);

    vec2 dtl = fsuv - ftl;
    vec2 dtr = fsuv - ftr;
    vec2 dbl = fsuv - fbl;
    vec2 dbr = fsuv - fbr;

	nex = ivec2(mod(prev + ivec2(1), n));
    tl = ivec2(prev.x, prev.y);
    tr = ivec2(nex.x, prev.y);
    bl = ivec2(prev.x, nex.y);
    br = ivec2(nex.x, nex.y);

    float dottl = dot(dtl, normalize((randFloat2(tl) * 2.f) - vec2(1)));
    float dottr = dot(dtr, normalize((randFloat2(tr) * 2.f) - vec2(1)));
    float dotbl = dot(dbl, normalize((randFloat2(bl) * 2.f) - vec2(1)));
    float dotbr = dot(dbr, normalize((randFloat2(br) * 2.f) - vec2(1)));

    vec2 w = vec2(fade(dtl.x), fade(dtl.y));
    // vec2 w = dtl;

    float ix0 = mix(dottl, dottr, w.x);
    float ix1 = mix(dotbl, dotbr, w.x);

    float ret = mix(ix0, ix1, w.y);
	// ret = dotbr;
    return (ret + 1.f) * 0.5f;
	// vec2 rand = randFloat2(br);
	// return rand.x * rand.y;
	// return (tl.x + 1.f) * (tl.y + 1.f);
}

float turbulence(vec2 uv, ivec2 n, int octaves)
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

#endif // RANDOM_MODULE
