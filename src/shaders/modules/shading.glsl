#include "utils.glsl"

struct Light
{
	vec4   dir;
	vec3   color;
};

struct DoubleLight
{
	vec3   dir;
	double d;
	vec3   color;
};

struct DirectionalLight
{
	vec3 dir;
	vec3 color;
};

struct PointLight
{
	vec4 pos;
	vec4 color;
};

struct DoublePointLight
{
	dvec3 pos;
	vec3 color;
};

DoubleLight standard_double_light(DoublePointLight p, dvec3 hitp)
{
	DoubleLight l =
	    DoubleLight(vec3(vec3(hitp) - p.pos), distance(dvec3(p.pos), hitp), p.color);
	l.dir.xyz /= float(l.d);

	return l;
}

Light standard_light(PointLight p, vec3 hitp)
{
	Light l = Light(vec4(vec3(hitp - p.pos.xyz), 1), p.color.xyz);
	l.dir.w = length(l.dir.xyz);
	l.dir.xyz /= l.dir.w;

	return l;
}

float lambert(vec3 l, vec3 n)
{
	return max(0, dot(-l, n));
}

float ggx(vec3 l, vec3 n, vec3 v, float roughness)
{
	// float alpha2 = roughness * roughness;
	// float alpha4 = alpha2 * alpha2;

	float alpha4 = roughness;

	vec3 h = normalize(l + v);
	float ndoth         = max(0, dot(n, h));
	float bracket_stuff = ndoth * ndoth * (alpha4 - 1.f) + 1.f;
	float ret           = alpha4 / (PI * bracket_stuff * bracket_stuff);
	if (isnan(ret) || isinf(ret)) ret = 0.f;
	return min(ret, 100.f);
}

float phong(vec3 l, vec3 n, vec3 v, float roughness)
{
	float alpha2 = roughness * roughness;
	float alpha4 = alpha2 * alpha2;

	vec3  h     = normalize(l + v);
	float ndoth = max(0, dot(n, h));

	// return pow(ndoth, 1.f/alpha4);
	return pow(ndoth, 1.f/roughness);
}

vec3 fresnel(vec3 h, vec3 v, vec3 c0)
{
	// schlicks fresnel approx
	return c0 + (vec3(1) - c0) * pow(1.f - max(0.0f, dot(h, v)), 5);
}

float geometric1(float ndotv, float roughness)
{
	float k = roughness + 1;
	k *= k;
	k /= 8;

	float ret   = ndotv / (ndotv * (1 - k) + k);
	if (isnan(ret) || isinf(ret)) return 0.0f;
	return ret;
}

float geometric(float ndotv, float ndotl, float roughness)
{
	return geometric1(ndotv, roughness) * geometric1(ndotl, roughness);
}

float cook_torrance(vec3 l, vec3 n, vec3 eye, float roughness)
{
	vec3 v = normalize(-eye);
	l =  normalize(-l);
	n = normalize(n);
	// float ndotl = dot(n, l);
	// float ndotv = dot(n, v);
	float ndotv = max(0, dot(n, v));
	float ndotl = max(0, dot(n, l));
	if (ndotl < 0) return 0.f;
	float d = ggx(l, n, v, roughness);
	float g = geometric(ndotv, ndotl, roughness);
	float ret   = d * g / (4.f * ndotl * ndotv);
	ret = max(0, ret);
	return ret;
}
