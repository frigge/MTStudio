#ifndef SHADING_H
#define SHADING_H

#include "utils.glsl"
#include "lights.glsl"
#include "materials.glsl"

mat3 localCoords(vec3 n, vec3 eye)
{
	vec3 y = n;
	vec3 x = normalize(cross(y, eye));
	vec3 z = normalize(cross(y, x));

	return mat3(x, y, z);
}

mat3 get_tangent_space(vec3 tangent, vec3 n)
{
	vec3 bitangent = normalize(cross(tangent, n));
	mat3 tangentTrans = mat3(-bitangent, -tangent, n);
	return tangentTrans;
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

float lambert(vec3 l, vec3 n)
{
	return max(0, dot(-l, n));
}

float phong(vec3 l, vec3 n, vec3 v, float roughness)
{
	vec3  h     = normalize(l + v);
	float ndoth = max(0, dot(n, h));

	return pow(ndoth, 1.f/roughness);
}

float ggx(vec3 l, vec3 n, vec3 v, float roughness)
{
	float alpha2 = roughness * roughness;
	float alpha4 = alpha2 * alpha2;

	vec3 h = normalize(l + v);
	float ndoth         = max(0, dot(n, h));
	float bracket_stuff = ndoth * ndoth * (alpha4 - 1.f) + 1.f;
	float ret           = alpha4 / (PI * bracket_stuff * bracket_stuff);
	if (isnan(ret) || isinf(ret)) ret = 0.f;
	return min(ret, 100.f);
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

//cook-torrance without fresnel, because it is used later to mix
//specular and diffuse
float cook_torrance(vec3 l, vec3 n, vec3 eye, float roughness)
{
	if (roughness < 0.0001f) return 0.f;
	vec3 v = normalize(-eye);
	l =  normalize(-l);
	n = normalize(n);
	if (dot(n, v) < 0) n = n * -1;
	float ndotv = max(0, dot(n, v));
	float ndotl = max(0, dot(n, l));
	if (ndotl < 0.0001) return 0.f;
	float d = ggx(l, n, v, roughness);
	float g = geometric(ndotv, ndotl, roughness);
	return max(0, d * g / (4.f * ndotl * ndotv));
}

// struct PBRMaterial { float bla; };
// struct Light { float bla; };
// vec3 test(PBRMaterial mat, Light directionalLight) { return vec3(0); }

#ifdef MATERIAL_INPUTS_MODULE
vec3 compute_shading(PBRMaterial mat,
                     Light       directionalLight,
                     vec3        n,
                     vec3        eye,
                     vec3        diffuse_env,
                     vec3        specular_env)
{
	vec3 h = normalize(-eye + -directionalLight.dir.xyz);

	vec3 reflection = reflect(eye, n);

	float specular =
	    cook_torrance(directionalLight.dir.xyz, n, eye, mat.roughness).r;

	float diffuse = lambert(directionalLight.dir.xyz, n);

	vec3 dielectric_fres    = fresnel(h, -eye, vec3(mat.specular));
	vec3 dielectric_shading =
	    (1.f - dielectric_fres) * diffuse * mat.albedo.rgb * diffuse_env +
	    specular * dielectric_fres * specular_env;
	vec3 electric_fres    = fresnel(h, -eye, mat.albedo.rgb);
	vec3 electric_shading = specular * electric_fres * specular_env;

	vec3 shading = mix(dielectric_shading, electric_shading, mat.metalness);
	shading *= directionalLight.color;
	return shading;
}

vec3 compute_shading(PBRMaterial mat, Light directionalLight, vec3 n, vec3 eye) 
{
	return compute_shading(mat, directionalLight, n, eye, vec3(1), vec3(1));
}

#endif

#endif // SHADING_H
