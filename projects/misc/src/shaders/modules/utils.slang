public static const float PI = 3.1415926535;
public static const float INVPI = 0.318309886184f;

public static const float FLT_MAX = 1.e10f;
public static const float FLT_EPS = 1.e-10f;

public struct BBox
{
	public float3 bbmin, bbmax;
};

public struct Ray
{
	public float3 o;
	public float3 dir;
	public float tmin;
	public float tmax;
};

public struct Plane
{
	public float3 p;
	public float3 n;
};

public struct Rect
{
	public Plane plane;
	public float3  tangent;
	public float3  bitangent;
	public float2  size;
};

public struct Rect2D
{
	public float2 min;
	public float2 max;
};


Rect2D create_rect2d(float2 center, float2 radius)
{
	Rect2D ret = Rect2D(float2(-radius), float2(radius));
	ret.min += center;
	ret.max += center;
	return ret;
}

float2 to_global(Rect2D rect, float2 local)
{
	return local * (rect.max - rect.min) + rect.min;
}

float2 center(Rect2D rect)
{
	return (rect.min + rect.max) * 0.5f;
}

void add(inout Rect2D rect, float2 v)
{
	rect.min += v;
	rect.max += v;
}

void mul(inout Rect2D rect, float2 v)
{
	rect.min *= v;
	rect.max *= v;
}
void scale_rect(inout Rect2D rect, float2 s)
{
	float2 c = center(rect);
	add(rect, -c);
	mul(rect, s);
	add(rect, c);
}

struct Lightfield
{
	Rect rect1;
	Rect rect2;
	int2 viewcnt;
};

float sum(float4 x)
{
	return x.x + x.y + x.z + x.w;
}

int biggest_dim(float3 value)
{
	// return int(value.y > value.x || value.z > value.x) * (1 + int(value.z > value.y));
	return (int(value.y > value.x) | int(value.z > value.x)) << int(value.z > value.y);
}

int smallest_dim(float3 value)
{
	return int(value.y < value.x || value.z < value.x) * (1 + int(value.z < value.y));
}

bool intersect(Plane p, Ray r, inout float dist)
{
	float ndotd = dot(r.dir, p.n);
	float d = (dot(p.p, p.n) - dot(r.o, p.n)) / ndotd;

	if (d > 0.f && d < dist) {
		dist = d;
		return true;
	}
	return false;
}

bool intersect(Rect rect, Ray r, inout float dist, out float2 uv)
{
	float d   = dist;
	bool  hit = intersect(rect.plane, r, d);
	float3  x   = r.o + d * r.dir;

	//rectangle is centered around plane.p
	float3 p = rect.plane.p - (rect.tangent * rect.size.x * 0.5f) - (rect.bitangent * rect.size.y * 0.5f);
	float3  px  = x - p;
	uv        = float2(dot(px, rect.tangent), dot(px, rect.bitangent));
	uv /= rect.size;

	if (hit && uv.x > 0.f && uv.y > 0.f && uv.x < 1.f && uv.y < 1.f) {
		dist = d;
		return true;
	}
	return false;
}

bool intersect(Lightfield  lf,
               Ray         r,
               inout float dist,
               out float2    uv1,
               out float2    uv2,
               out uint2   lfidx,
               out float4    view_weights)
{
	float dist1 = dist;
	float dist2 = dist;
	bool hit1 = intersect(lf.rect1, r, dist1, uv1);
	bool hit2 = intersect(lf.rect2, r, dist2, uv2);
	float2 lfuv = uv2 * lf.viewcnt;
	lfidx = uint2(lfuv) % lf.viewcnt;
	lfuv -= float2(uint2(lfuv));
	uv2 = (float2(lfidx) + uv2) / float2(lf.viewcnt);

	if (hit1 && hit2) {
		view_weights = float4((1.f - lfuv.x) * (1.f - lfuv.y),
		                    lfuv.x * (1.f - lfuv.y),
		                    (1.f - lfuv.x) * lfuv.y,
		                    lfuv.x * lfuv.y);
		return true;
	}
	view_weights = float4(0);
	return false;
}

float2 tile_uv(float2 uv, float2 cnt)
{
	return fmod(uv * cnt, float2(1.f));
}

float3 polar_to_cartesian(float cosTheta, float sinTheta, float cosPhi, float sinPhi)
{
	return float3(sinTheta * cosPhi, sinTheta * sinPhi, cosTheta);
}

float2 cartesian_to_polar(float3 dir)
{
	float2 uv;
	uv.x = (atan2(dir.x, dir.z) + PI) / (2 * PI);
	uv.y = max(0.f, min(1.f, acos(dir.y) / PI));
	// uv.t = 1.f - uv.t;
	return uv;
}

float3 lf_hemisphere_subdiv(float2 tuv, int2 tile_idx, int2 size, int2 tiling)
{
	int2 hemisphere_quantization = size / tiling;
	int2 dir_idx = int2(tuv * hemisphere_quantization);
	int2 global_dir_idx = dir_idx + tile_idx * hemisphere_quantization;

	float2 polar = float2(dir_idx) / float2(hemisphere_quantization) * float2(PI, 2.f * PI);
	return polar_to_cartesian(cos(polar.x), sin(polar.x), cos(polar.y), sin(polar.y));
}

float4 sample_lightfield(Sampler2D img, float3 eye, float2 uv, int2 tiling)
{
	int2 tile_idx = int2(uv * tiling);
	float2 tile_frac = uv * tiling - float2(tile_idx);
	float2 tuv = tile_uv(uv, tiling);

	float2 dir_uv = cartesian_to_polar(eye);

	//bilinear interpolation
	float weight[] = {(1.f - tile_frac.x) * (1.f - tile_frac.y),
	                  tile_frac.x * (1.f - tile_frac.y),
	                  (1.f - tile_frac.x) * tile_frac.y,
	                  tile_frac.x * tile_frac.y};

	float2 global_dir_uv[] = {
	    (float2(tile_idx + int2(0, 0)) + dir_uv) / float2(tiling),
	    (float2(tile_idx + int2(1, 0)) + dir_uv) / float2(tiling),
	    (float2(tile_idx + int2(0, 1)) + dir_uv) / float2(tiling),
	    (float2(tile_idx + int2(1, 1)) + dir_uv) / float2(tiling)};

	// return texture(aperture, global_dir_uv).rg;
	return img.Sample(global_dir_uv[0]) * weight[0] +
	       img.Sample(global_dir_uv[1]) * weight[1] +
	       img.Sample(global_dir_uv[2]) * weight[2] +
	       img.Sample(global_dir_uv[3]) * weight[3];
}

bool intersect(BBox box, Ray r, out float nearPlane, out float farPlane)
{
	nearPlane = -FLT_MAX;
	farPlane  = FLT_MAX;

	float3 invdir = 1.f / r.dir;
	float     xnear  = (box.bbmin.x - r.o.x) * invdir.x;
	float     xfar   = (box.bbmax.x - r.o.x) * invdir.x;
	nearPlane        = max(nearPlane, min(xnear, xfar));
	farPlane         = min(farPlane, max(xnear, xfar));

	float ynear = (box.bbmin.y - r.o.y) * invdir.y;
	float yfar  = (box.bbmax.y - r.o.y) * invdir.y;
	nearPlane   = max(nearPlane, min(ynear, yfar));
	farPlane    = min(farPlane, max(ynear, yfar));

	float znear = (box.bbmin.z - r.o.z) * invdir.z;
	float zfar  = (box.bbmax.z - r.o.z) * invdir.z;
	nearPlane   = max(nearPlane, min(znear, zfar));
	farPlane    = min(farPlane, max(znear, zfar));

	return nearPlane < farPlane && nearPlane > 0;
}

float4 project(float4x4 mat, float4 v)
{
	v = mul(v, mat);
	v /= v.w;
	return v;
}

float3 project(float4x4 mat, float3 point)
{
	float4 v = float4(point, 1);
	v = mul(v, mat);
	v /= v.w;
	return v.xyz;
}

Ray createCameraRay(float2 uv,
                    float4x4 mvInverse,
                    float4x4 projInverse,
                    float tmin,
                    float tmax)
{
	float2 d = uv * 2.0 - 1.0;

	//origin needs to start at the image plane because otherwise the
	//orthographic projection doesn't work.

    //project to near plane
	float4 origin = mul(float4(d, 0, 1), projInverse);
    //project to far plane
	float4 target = mul(float4(d, 1, 1), projInverse);
	origin.xyz /= origin.w;
	target.xyz /= target.w;
	Ray r;
	r.tmin = tmin;
	r.tmax = tmax;

	r.o = mul(float4(origin.xyz, 1), mvInverse).xyz;
	r.dir = mul(float4(normalize(target.xyz - origin.xyz), 0), mvInverse).xyz;

	return r;
}

void applyDofSquaredAperture(
    inout Ray r, float4x4 mv, float focalPlaneDist, float apertureSize, float2 xi)
{
    //the ray is in worldspace
	float3 n = -mv[2].xyz;
	float3 focalPlaneP = mv[3].xyz + n * focalPlaneDist;
	float3 focalDir = (dot(focalPlaneP, n) - dot(r.o, n)) / dot(r.dir, n) * r.dir;
	float3 focalPoint = r.o + focalDir;
	xi = xi - 0.5;
	xi *= apertureSize;
	r.o += (mv[0].xyz * xi.x + mv[1].xyz * xi.y);
	r.dir = normalize(focalPoint - r.o);
}

void applyDofCircularAperture(
    inout Ray r, float4x4 mv, float focalPlaneDist, float apertureSize, float2 xi)
{
    //the ray is in worldspace
    //mv is object to world matrix
    float3 n = -mv[2].xyz;
	float3 focalPlaneP = mv[3].xyz + n * focalPlaneDist;
	float3 focalDir = ((dot(focalPlaneP, n) - dot(r.o, n)) / dot(r.dir, n)) * r.dir;
	float3 focalPoint = r.o + focalDir;
	xi *= 2.f * PI;
	r.o += (mv[0].xyz * sin(xi.x) + mv[1].xyz * cos(xi.x)) * sqrt(xi.y) *
	       apertureSize * 0.5;
	r.dir = normalize(focalPoint - r.o);
}

Ray createCameraRay(float2 uv,
                    float4x4 mvInverse,
                    float4x4 projInverse)
{
	return createCameraRay(
	    uv, mvInverse, projInverse, 0.01f, FLT_MAX);
}

static const float invsqrt2pi = rsqrt(2.f * PI);

float gaussian(float x, float sigma)
{
	return 1.f / sigma * invsqrt2pi * exp(-0.5f * (x * x) / (sigma * sigma));
}

public float half_gaussian(float x, float sigma)
{
	return exp(-0.5f * x * x / (sigma * sigma));
}

#ifdef BUFFER_REF
#extension GL_EXT_shader_16bit_storage : enable
layout (buffer_reference) buffer FloatBuffer {
	float values[];
};

layout (buffer_reference) buffer XFormBuffer {
	float4x4 values[];
};

layout (buffer_reference) buffer UIntBuffer {
	uint values[];
};

layout (buffer_reference) buffer UInt16Buffer {
	uint16_t values[];
};

layout (buffer_reference) buffer UIntSizedBuffer {
    uint size;
	uint values[];
};

float3 get_float3(FloatBuffer buf, uint idx)
{
	return float3(buf.values[idx * 3 + 0],
	            buf.values[idx * 3 + 1],
	            buf.values[idx * 3 + 2]);
}

float4 get_float4(FloatBuffer buf, uint idx)
{
	return float4(buf.values[idx * 4 + 0],
	            buf.values[idx * 4 + 1],
	            buf.values[idx * 4 + 2],
	            buf.values[idx * 4 + 3]);
}

float2 get_float2(FloatBuffer buf, uint idx)
{
	return float2(buf.values[idx * 2 + 0],
	            buf.values[idx * 2 + 1]);
}

void set_float3(FloatBuffer buf, uint idx, float3 value)
{
	buf.values[idx * 3 + 0] = value.x;
	buf.values[idx * 3 + 1] = value.y;
	buf.values[idx * 3 + 2] = value.z;
}

void set_float4(FloatBuffer buf, uint idx, float4 value)
{
	buf.values[idx * 4 + 0] = value.x;
	buf.values[idx * 4 + 1] = value.y;
	buf.values[idx * 4 + 2] = value.z;
	buf.values[idx * 4 + 3] = value.w;
}

void set_float2(FloatBuffer buf, uint idx, float2 value)
{
	buf.values[idx * 2 + 0] = value.x;
	buf.values[idx * 2 + 1] = value.y;
}


uint binary_search(FloatBuffer ref, uint size, float x)
{
	uint idx   = 0;
	uint start = 0;
	uint end = size;

	while (true) {
		if ((end - start) <= 1) {
			idx = start;
			break;
		}
		idx = start + uint((end - start) * 0.5f);
		if (x >= ref.values[idx-1] && x < ref.values[idx]) break;
		if (x > ref.values[idx]) {
			start = idx;
		} else {
			end = idx;
		}
	}
	
	return idx;
}
#endif //BUFFER_REF

//look for the biggest value, in cdf_images within the range [star .. end) that is smaller than or equal to x
float binary_search(Sampler2D cdf_image, float x, int row, int start, int end)
{
	int2 size;
	cdf_image.GetDimensions(size.x, size.y);

	row = min(row, size.y - 1);

	end = min(size.x - 1, end);

	int idx = 0;

	float start_value = cdf_image.Load(int3(start, row, 0)).x;
	float end_value = cdf_image.Load(int3(end, row, 0)).x;
	float inv_max_value = 1.f / (end_value - start_value);
	if (isnan(inv_max_value)) return x;

	while (true) {
		if ((end - start) <= 1) {
			idx = start;
			break;
		}
		idx = int(start + (end - start) * 0.5f);
		if (x >= (((cdf_image.Load(int3(idx, row, 0)).x) - start_value) *
		          inv_max_value)) {
			start = idx;
		} else {
			end = idx;
		}
	}

	idx      = max(0, idx - 1);
	int nidx = min(size.x - 1, idx + 1);

	float cdf = ((cdf_image.Load(int3(idx, row, 0)).x) - start_value) *
	            inv_max_value;
	float cdf_n = ((cdf_image.Load(int3(nidx, row, 0)).x) - start_value) *
	              inv_max_value;

	float frac = 0.f;
	if (nidx > idx && cdf_n > cdf) frac = (x - cdf) / (cdf_n - cdf);

	float s = min(float(end), float(idx) + frac);
	s = s / float(size.x);

	return s;
}

float3 importance_sample(Sampler2D cdf_image,
                         Sampler2D pdf_image,
                         float2    xi,
                         float2    cdf_min,
                         float2    cdf_max)
{
	int2 size;
	cdf_image.GetDimensions(size.x, size.y);
	float3 ret = float3(xi.x, xi.y, 1.f);

	int start = int(size.x * cdf_min.y);
	int end   = int(size.x * cdf_max.y);
	ret.y     = binary_search(cdf_image, xi.x, size.y - 1, start, end);

	start = int(size.x * cdf_min.x);
	end   = int(size.x * cdf_max.x);

	float y     = ret.y * size.x;
	float frac  = y - int(y);
	ret.x = binary_search(cdf_image, xi.y, int(y), start, end) * (1.f - frac) +
	        binary_search(cdf_image, xi.y, int(y + 1), start, end) * frac;
	        

	float pdf = pdf_image.SampleLevel(ret.xy, 0).x * size.x * (size.y - 1) /
	            cdf_image.SampleLevel(int2(size.x - 1, size.y - 1), 0).x;

	return float3(ret.xy, pdf);
}

float3 importance_sample_int(Sampler2D cdf_image,
                             Sampler2D pdf_image,
                             float2    xi,
                             float2    cdf_min,
                             float2    cdf_max)
{
	int2 size;
	cdf_image.GetDimensions(size.x, size.y);
	float3 ret = float3(xi.x, xi.y, 1.f);

	int start = int(size.x * cdf_min.y);
	int end   = int(size.x * cdf_max.y);
	ret.y     = binary_search(cdf_image, xi.x, size.y - 1, start, end);

	start = int(size.x * cdf_min.x);
	end   = int(size.x * cdf_max.x);

	float y     = ret.y * size.y;
	float frac  = y - int(y);
	ret.x = binary_search(cdf_image, xi.y, int(y), start, end);

	float pdf =
	    pdf_image.Load(int3(int2(int(ret.x * float(size.x)), int(ret.y * float(size.y - 1))), 0)).x *
	    size.x * size.y /
	    cdf_image.Load(int3(size.x - 1, size.y - 1, 0) ).x;

	return float3(ret.xy, pdf);
}

float3 importance_sample(Sampler2D cdf_image, Sampler2D pdf_image, float2 xi)
{
	return importance_sample(cdf_image, pdf_image, xi, float2(0), float2(1));
}

float3 importance_sample_int(Sampler2D cdf_image, Sampler2D pdf_image, float2 xi)
{
	return importance_sample_int(cdf_image, pdf_image, xi, float2(0), float2(1));
}
