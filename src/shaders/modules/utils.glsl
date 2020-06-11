#ifndef GLSL_UTILS
#define GLSL_UTILS

#ifndef PI
#define PI 3.1415926535
#endif

#define FLT_MAX 1.e10f

struct BBox
{
	vec3 bbmin, bbmax;
};

struct Ray
{
	vec3 o, dir;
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

bool intersectBox(BBox box, Ray r, out float nearPlane, out float farPlane)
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

Ray createCameraRay(vec2 pixelCenter,
                    vec2 res,
                    mat4 mvInverse,
                    mat4 projInverse)
{
	const vec2 inUV = pixelCenter/res;
	vec2 d = inUV * 2.0 - 1.0;

	vec4 target = projInverse * vec4(d.x, d.y, 1, 1);
	Ray r;

	target.xyz /= target.w;
	r.dir = (mvInverse*vec4(normalize(target.xyz), 0)).xyz;
	r.dir.y *= -1;
	r.o = (mvInverse * vec4(0,0,0,1)).xyz;

	return r;
}

vec3 hsv2rgb(vec3 c)
{
  vec4 K = vec4(1.0, 2.0 / 3.0, 1.0 / 3.0, 3.0);
  vec3 p = abs(fract(c.xxx + K.xyz) * 6.0 - K.www);
  return c.z * mix(K.xxx, clamp(p - K.xxx, 0.0, 1.0), c.y);
}

float wavelength_to_hue(float wavelength)
{
	return (650.f - wavelength) / (650.f - 475.f);
}

vec3 wavelength_to_rgb(float wavelength, float intensity)
{
	return hsv2rgb(vec3(wavelength_to_hue(wavelength), 1.f, intensity));
}

// #include "wavelength_cie_conversion.glsl"

#ifdef IMPORTANCE_SAMPLE_IMAGE_NAME
float binary_search(float x, int row)
{
	ivec2 size = imageSize(IMPORTANCE_SAMPLE_IMAGE_NAME).xy;

	row = min(row, size.y - 1);

	int start = 0;
	int end   = size.x;
	int idx   = 0;

	float inv_max_value =
	    1.f / imageLoad(IMPORTANCE_SAMPLE_IMAGE_NAME, ivec2(size.x - 1, row)).r;
	if (isnan(inv_max_value)) return x;

	while (true) {
		if ((end - start) == 1) {
			idx = start;
			break;
		}
		idx = int(start + (end - start) * 0.5f);
		if (x >= (imageLoad(IMPORTANCE_SAMPLE_IMAGE_NAME, ivec2(idx, row)).r *
		          inv_max_value)) {
			start = idx;
		} else {
			end = idx;
		}
	}

	idx      = max(0, idx - 1);
	int nidx = min(size.x - 1, idx + 1);

	float cdf = imageLoad(IMPORTANCE_SAMPLE_IMAGE_NAME, ivec2(idx, row)).r *
	            inv_max_value;
	float cdf_n = imageLoad(IMPORTANCE_SAMPLE_IMAGE_NAME, ivec2(nidx, row)).r *
	              inv_max_value;

	float frac = 0.f;
	if (nidx > idx && cdf_n > cdf) frac = (x - cdf) / (cdf_n - cdf);

	float s = (float(idx) + frac) / size.x;

	s = min(1.f, max(0.f, s));

	return s;
}

vec3 importance_sample(vec2 xi)
{
	ivec2 size = imageSize(IMPORTANCE_SAMPLE_IMAGE_NAME).xy;
	vec3  ret  = vec3(xi.x, xi.y, 1.f);
	ret.y      = binary_search(xi.x, size.y - 1);

	float y    = ret.y * (size.y - 1);
	float frac = ret.z * size.y;
	frac       = frac - int(frac);
	ret.x      = binary_search(xi.y, int(y)) * (1.f - frac) +
	        binary_search(xi.y, int(y + 1)) * frac;

	float pdf = 1.f;

	return vec3(ret.xy, pdf);
}
#endif

#endif
