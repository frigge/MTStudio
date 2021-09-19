#ifndef LIGHTS_H
#define LIGHTS_H

#include "modules/utils.glsl"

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

struct AreaLight
{
	mat4 trans;
	vec4 color;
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

float area_light_area(AreaLight light) {
	return length(cross(light.trans[0].xyz, light.trans[1].xyz));
}

vec3 area_light_sample(AreaLight light, vec2 random_spot) {
	return (light.trans * vec4(random_spot, 0, 1)).xyz;
}

float area_light_intersect(AreaLight light, Ray ray)
{
	// Moeller–Trumbore intersection algorithm
	vec3 h = cross(vec3(ray.dir), vec3(light.trans[1]));
	float a = dot(vec3(light.trans[0]), h);
	if (a > -FLT_EPS && a < FLT_EPS) return -1;
	float f = 1.0 / a;
	vec3 s = vec3(ray.o) - light.trans[3].xyz;
	float u = f * dot(s, h);
	if (u < 0.0 || u > 1.0) return -1;
	vec3 q = cross(s, light.trans[0].xyz);
	float v = f * dot(vec3(ray.dir), q);
	if (v < 0.0 || v > 1.0) return -1;
	return f * dot(light.trans[1].xyz, q);
}

#endif // LIGHTS_H
