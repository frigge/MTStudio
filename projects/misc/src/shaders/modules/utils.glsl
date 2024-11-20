#ifndef GLSL_UTILS
#define GLSL_UTILS

#ifndef PI
#define PI 3.1415926535
#endif

#define FLT_MAX 1.e10f
#define FLT_EPS 1.e-10f

struct BBox
{
	vec3 bbmin, bbmax;
};

struct Ray
{
	vec3 o;
	vec3 dir;
	float tmin;
	float tmax;
};

struct Plane
{
	vec3 p;
	vec3 n;
};

struct Rect
{
	Plane plane;
	vec3  tangent;
	vec3  bitangent;
	vec2  size;
};

struct Rect2D
{
	vec2 min;
	vec2 max;
};


Rect2D create_rect2d(vec2 center, vec2 radius)
{
	Rect2D ret = Rect2D(vec2(-radius), vec2(radius));
	ret.min += center;
	ret.max += center;
	return ret;
}

vec2 to_global(Rect2D rect, vec2 local)
{
	return local * (rect.max - rect.min) + rect.min;
}

vec2 center(Rect2D rect)
{
	return (rect.min + rect.max) * 0.5f;
}

void add(inout Rect2D rect, vec2 v)
{
	rect.min += v;
	rect.max += v;
}

void mul(inout Rect2D rect, vec2 v)
{
	rect.min *= v;
	rect.max *= v;
}
void scale_rect(inout Rect2D rect, vec2 s)
{
	vec2 c = center(rect);
	add(rect, -c);
	mul(rect, s);
	add(rect, c);
}

struct Lightfield
{
	Rect rect1;
	Rect rect2;
	ivec2 viewcnt;
};

float sum(vec4 x)
{
	return x.x + x.y + x.z + x.w;
}

int biggest_dim(vec3 value)
{
	// return int(value.y > value.x || value.z > value.x) * (1 + int(value.z > value.y));
	return (int(value.y > value.x) | int(value.z > value.x)) << int(value.z > value.y);
}

int smallest_dim(vec3 value)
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

bool intersect(Rect rect, Ray r, inout float dist, out vec2 uv)
{
	float d   = dist;
	bool  hit = intersect(rect.plane, r, d);
	vec3  x   = r.o + d * r.dir;

	//rectangle is centered around plane.p
	vec3 p = rect.plane.p - (rect.tangent * rect.size.x * 0.5f) - (rect.bitangent * rect.size.y * 0.5f);
	vec3  px  = x - p;
	uv        = vec2(dot(px, rect.tangent), dot(px, rect.bitangent));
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
               out vec2    uv1,
               out vec2    uv2,
               out uvec2   lfidx,
               out vec4    view_weights)
{
	float dist1 = dist;
	float dist2 = dist;
	bool hit1 = intersect(lf.rect1, r, dist1, uv1);
	bool hit2 = intersect(lf.rect2, r, dist2, uv2);
	vec2 lfuv = uv2 * lf.viewcnt;
	lfidx = uvec2(lfuv) % lf.viewcnt;
	lfuv -= vec2(uvec2(lfuv));
	uv2 = (vec2(lfidx) + uv2) / vec2(lf.viewcnt);

	if (hit1 && hit2) {
		view_weights = vec4((1.f - lfuv.x) * (1.f - lfuv.y),
		                    lfuv.x * (1.f - lfuv.y),
		                    (1.f - lfuv.x) * lfuv.y,
		                    lfuv.x * lfuv.y);
		return true;
	}
	return false;
}

vec2 tile_uv(vec2 uv, vec2 cnt)
{
	return mod(uv * cnt, vec2(1.f));
}

vec3 polar_to_cartesian(float cosTheta, float sinTheta, float cosPhi, float sinPhi)
{
	return vec3(sinTheta * cosPhi, sinTheta * sinPhi, cosTheta);
}

vec2 cartesian_to_polar(vec3 dir)
{
	vec2 uv;
	uv.s = (atan(dir.x, dir.z) + PI) / (2 * PI);
	uv.t = max(0.f, min(1.f, acos(dir.y) / PI));
	// uv.t = 1.f - uv.t;
	return uv;
}

vec3 lf_hemisphere_subdiv(vec2 tuv, ivec2 tile_idx, ivec2 size, ivec2 tiling)
{
	ivec2 hemisphere_quantization = size / tiling;
	ivec2 dir_idx = ivec2(tuv * hemisphere_quantization);
	ivec2 global_dir_idx = dir_idx + tile_idx * hemisphere_quantization;

	vec2 polar = vec2(dir_idx) / vec2(hemisphere_quantization) * vec2(PI, 2.f * PI);
	return polar_to_cartesian(cos(polar.x), sin(polar.x), cos(polar.y), sin(polar.y));
}

vec4 sample_lightfield(sampler2D img, vec3 eye, vec2 uv, ivec2 tiling)
{
	ivec2 tile_idx = ivec2(uv * tiling);
	vec2 tile_frac = uv * tiling - vec2(tile_idx);
	vec2 tuv = tile_uv(uv, tiling);

	vec2 dir_uv = cartesian_to_polar(eye);

	//bilinear interpolation
	float weight[] = {(1.f - tile_frac.x) * (1.f - tile_frac.y),
	                  tile_frac.x * (1.f - tile_frac.y),
	                  (1.f - tile_frac.x) * tile_frac.y,
	                  tile_frac.x * tile_frac.y};

	vec2 global_dir_uv[] = {
	    (vec2(tile_idx + ivec2(0, 0)) + dir_uv) / vec2(tiling),
	    (vec2(tile_idx + ivec2(1, 0)) + dir_uv) / vec2(tiling),
	    (vec2(tile_idx + ivec2(0, 1)) + dir_uv) / vec2(tiling),
	    (vec2(tile_idx + ivec2(1, 1)) + dir_uv) / vec2(tiling)};

	// return texture(aperture, global_dir_uv).rg;
	return texture(img, global_dir_uv[0]) * weight[0] +
	       texture(img, global_dir_uv[1]) * weight[1] +
	       texture(img, global_dir_uv[2]) * weight[2] +
	       texture(img, global_dir_uv[3]) * weight[3];
}

bool intersect(BBox box, Ray r, out float nearPlane, out float farPlane)
{
	nearPlane = -FLT_MAX;
	farPlane  = FLT_MAX;

	vec3 invdir = 1.f / r.dir;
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

vec4 project(mat4 mat, vec4 v)
{
	v = mat * v;
	v /= v.w;
	return v;
}

vec3 project(mat4 mat, vec3 point)
{
	vec4 v = vec4(point, 1);
	v = mat * v;
	v /= v.w;
	return v.xyz;
}

Ray createCameraRay(vec2 uv,
                    mat4 mvInverse,
                    mat4 projInverse,
                    float tmin,
                    float tmax)
{
	vec2 d = uv * 2.0 - 1.0;

	//origin needs to start at the image plane because otherwise the
	//orthographic projection doesn't work.

    //project to near plane
	vec4 origin = projInverse * vec4(d, 0, 1);
    //project to far plane
	vec4 target = projInverse * vec4(d, 1, 1);
	origin.xyz /= origin.w;
	target.xyz /= target.w;
	Ray r;
	r.tmin = tmin;
	r.tmax = tmax;

	r.o = (mvInverse * vec4(origin.xyz, 1)).xyz;
	r.dir = (mvInverse * vec4(normalize(target.xyz - origin.xyz), 0)).xyz;

	return r;
}

void applyDofSquaredAperture(
    inout Ray r, mat4 mv, float focalPlaneDist, float apertureSize, vec2 xi)
{
    //the ray is in worldspace
	vec3 n = -mv[2].xyz;
	vec3 focalPlaneP = mv[3].xyz + n * focalPlaneDist;
	vec3 focalDir = (dot(focalPlaneP, n) - dot(r.o, n)) / dot(r.dir, n) * r.dir;
	vec3 focalPoint = r.o + focalDir;
	xi = xi - 0.5;
	xi *= apertureSize;
	r.o += (mv[0].xyz * xi.x + mv[1].xyz * xi.y);
	r.dir = normalize(focalPoint - r.o);
}

void applyDofCircularAperture(
    inout Ray r, mat4 mv, float focalPlaneDist, float apertureSize, vec2 xi)
{
    //the ray is in worldspace
    //mv is object to world matrix
    vec3 n = -mv[2].xyz;
	vec3 focalPlaneP = mv[3].xyz + n * focalPlaneDist;
	vec3 focalDir = ((dot(focalPlaneP, n) - dot(r.o, n)) / dot(r.dir, n)) * r.dir;
	vec3 focalPoint = r.o + focalDir;
	xi *= 2.f * PI;
	r.o += (mv[0].xyz * sin(xi.x) + mv[1].xyz * cos(xi.x)) * sqrt(xi.y) *
	       apertureSize * 0.5;
	r.dir = normalize(focalPoint - r.o);
}

Ray createCameraRay(vec2 uv,
                    mat4 mvInverse,
                    mat4 projInverse)
{
	return createCameraRay(
	    uv, mvInverse, projInverse, 0.01f, FLT_MAX);
}

float invsqrt2pi = inversesqrt(2.f * PI);

float gaussian(float x, float sigma)
{
	return 1.f / sigma * invsqrt2pi * exp(-0.5f * (x * x) / (sigma * sigma));
}

float half_gaussian(float x, float sigma)
{
	return exp(-0.5f * x * x / (sigma * sigma));
}

#ifdef BUFFER_REF
#extension GL_EXT_shader_16bit_storage : enable
layout (buffer_reference) buffer FloatBuffer {
	float values[];
};

layout (buffer_reference) buffer XFormBuffer {
	mat4 values[];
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

vec3 get_vec3(FloatBuffer buf, uint idx)
{
	return vec3(buf.values[idx * 3 + 0],
	            buf.values[idx * 3 + 1],
	            buf.values[idx * 3 + 2]);
}

vec4 get_vec4(FloatBuffer buf, uint idx)
{
	return vec4(buf.values[idx * 4 + 0],
	            buf.values[idx * 4 + 1],
	            buf.values[idx * 4 + 2],
	            buf.values[idx * 4 + 3]);
}

vec2 get_vec2(FloatBuffer buf, uint idx)
{
	return vec2(buf.values[idx * 2 + 0],
	            buf.values[idx * 2 + 1]);
}

void set_vec3(FloatBuffer buf, uint idx, vec3 value)
{
	buf.values[idx * 3 + 0] = value.x;
	buf.values[idx * 3 + 1] = value.y;
	buf.values[idx * 3 + 2] = value.z;
}

void set_vec4(FloatBuffer buf, uint idx, vec4 value)
{
	buf.values[idx * 4 + 0] = value.x;
	buf.values[idx * 4 + 1] = value.y;
	buf.values[idx * 4 + 2] = value.z;
	buf.values[idx * 4 + 3] = value.w;
}

void set_vec2(FloatBuffer buf, uint idx, vec2 value)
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
float binary_search(sampler2D cdf_image, float x, int row, int start, int end)
{
	ivec2 size = textureSize(cdf_image, 0).xy;

	row = min(row, size.y - 1);

	end = min(size.x - 1, end);

	int idx = 0;

	float start_value = texelFetch(cdf_image, ivec2(start, row), 0).r;
	float end_value = texelFetch(cdf_image, ivec2(end, row), 0).r;
	float inv_max_value = 1.f / (end_value - start_value);
	if (isnan(inv_max_value)) return x;

	while (true) {
		if ((end - start) <= 1) {
			idx = start;
			break;
		}
		idx = int(start + (end - start) * 0.5f);
		if (x >= (((texelFetch(cdf_image, ivec2(idx, row), 0).r) - start_value) *
		          inv_max_value)) {
			start = idx;
		} else {
			end = idx;
		}
	}

	idx      = max(0, idx - 1);
	int nidx = min(size.x - 1, idx + 1);

	float cdf = ((texelFetch(cdf_image, ivec2(idx, row), 0).r) - start_value) *
	            inv_max_value;
	float cdf_n = ((texelFetch(cdf_image, ivec2(nidx, row), 0).r) - start_value) *
	              inv_max_value;

	float frac = 0.f;
	if (nidx > idx && cdf_n > cdf) frac = (x - cdf) / (cdf_n - cdf);

	float s = min(float(end), float(idx) + frac);
	s = s / float(size.x);

	return s;
}

vec3 importance_sample(sampler2D cdf_image,
                       sampler2D pdf_image,
                       vec2      xi,
                       vec2      cdf_min,
                       vec2      cdf_max)
{
	ivec2 size = textureSize(cdf_image, 0).xy;
	vec3 ret = vec3(xi.x, xi.y, 1.f);

	int start = int(size.x * cdf_min.y);
	int end   = int(size.x * cdf_max.y);
	ret.y     = binary_search(cdf_image, xi.x, size.y - 1, start, end);

	start = int(size.x * cdf_min.x);
	end   = int(size.x * cdf_max.x);

	float y     = ret.y * size.x;
	float frac  = y - int(y);
	ret.x = binary_search(cdf_image, xi.y, int(y), start, end) * (1.f - frac) +
	        binary_search(cdf_image, xi.y, int(y + 1), start, end) * frac;
	        

	float pdf = textureLod(pdf_image, ret.xy, 0).r * size.x * (size.y - 1) /
	            texelFetch(cdf_image, ivec2(size.x - 1, size.y - 1), 0).r;

	return vec3(ret.xy, pdf);
}

vec3 importance_sample_int(sampler2D cdf_image,
                           sampler2D pdf_image,
                           vec2      xi,
                           vec2      cdf_min,
                           vec2      cdf_max)
{
	ivec2 size = textureSize(cdf_image, 0).xy;
	vec3 ret = vec3(xi.x, xi.y, 1.f);

	int start = int(size.x * cdf_min.y);
	int end   = int(size.x * cdf_max.y);
	ret.y     = binary_search(cdf_image, xi.x, size.y - 1, start, end);

	start = int(size.x * cdf_min.x);
	end   = int(size.x * cdf_max.x);

	float y     = ret.y * size.y;
	float frac  = y - int(y);
	ret.x = binary_search(cdf_image, xi.y, int(y), start, end);

	float pdf =
	    texelFetch(pdf_image, ivec2(ret.xy * ivec2(size.x, size.y - 1)), 0).r *
	    size.x * size.y /
	    texelFetch(cdf_image, ivec2(size.x - 1, size.y - 1), 0).r;

	return vec3(ret.xy, pdf);
}

vec3 importance_sample(sampler2D cdf_image, sampler2D pdf_image, vec2 xi)
{
	return importance_sample(cdf_image, pdf_image, xi, vec2(0), vec2(1));
}

vec3 importance_sample_int(sampler2D cdf_image, sampler2D pdf_image, vec2 xi)
{
	return importance_sample_int(cdf_image, pdf_image, xi, vec2(0), vec2(1));
}

#endif
