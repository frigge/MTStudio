#ifndef LIGHTS_H
#define LIGHTS_H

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

const uint MESH = 1;
const uint POINTLIGHT = 2;
const uint RECTLIGHT = 3;
struct AreaLight
{
	vec4 pos;
	vec4 u;
	vec4 v;
	vec4 color;
	uint type;
};

float area_light_area(AreaLight light) {
	if (light.type == RECTLIGHT) return length(cross(light.u.xyz, light.v.xyz));
	return 1.0f;
}

vec3 area_light_sample(AreaLight light, vec2 random_spot) {
	if (light.type == RECTLIGHT) return light.pos.xyz + random_spot.x * light.u.xyz + random_spot.y * light.v.xyz;
	return light.pos.xyz;
}

float area_light_intersect(AreaLight light, Ray ray)
{
	const float t = -1.0f;

	if (light.type == RECTLIGHT) {
		// Moeller–Trumbore intersection algorithm
		vec3 h = cross(vec3(ray.dir), vec3(light.v));
		float a = dot(vec3(light.u), h);
		if (a > -FLT_EPS && a < FLT_EPS) return t;
		float f = 1.0 / a;
		vec3 s = vec3(ray.o) - vec3(light.pos);
		float u = f * dot(s, h);
		if (u < 0.0 || u > 1.0) return t;
		vec3 q = cross(s, vec3(light.u));
		float v = f * dot(vec3(ray.dir), q);
		if (v < 0.0 || v > 1.0) return t;
		return f * dot(vec3(light.v), q);
	}

	return t;
}

#endif // LIGHTS_H
