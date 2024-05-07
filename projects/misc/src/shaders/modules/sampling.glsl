#ifndef SAMPLING_H
#define SAMPLING_H

#include "modules/shading.glsl"
#include "modules/random.glsl"

#define MAX_UINT uint(4294967295)

bool is_dirac_pbr(PBRMaterial mat)
{
	float spec = mat.specular;
	spec *= (1.0 - mat.metalness) + dot(mat.albedo, mat.albedo) * mat.metalness;
	return spec > 0.0 && mat.roughness < 0.001;
}

vec3 polarToTangent(float cosTheta, float sinTheta, float cosPhi, float sinPhi)
{
	return vec3(sinTheta * cosPhi, sinTheta * sinPhi, cosTheta);
}

vec3 cosineHemisphere(vec2 xi)
{
	float phi      = 2 * PI * xi.x;
	float radius = sqrt(xi.y);
    vec3 ret = vec3(sin(phi), cos(phi), 0) * radius;
    ret.z = sqrt(1.f - ret.x * ret.x - ret.y * ret.y);
	return ret;
}

float ggx_probability(vec3 l, vec3 n, vec3 v, vec3 h, float roughness)
{
	return ggx(l, n, v, roughness) * abs(dot(h, n));
}

float diffuse_probability(vec3 l, vec3 n)
{
	return lambert(l, n) / PI;
}

float pbr_probability(PBRMaterial mat, vec3 incoming, vec3 outgoing, vec3 n, int is_diffuse_chain)
{
	vec3  albedo    = mat.albedo.rgb;
	float specular  = mat.specular;
	float metalness = mat.metalness;

	vec3  h               = normalize(-incoming + outgoing);
	vec3  spec_base_color = mix(vec3(specular), albedo, metalness);

	float diffuse_selection  = albedo.x + albedo.y + albedo.z;
	float specular_selection = specular;
	if (specular_selection > 0) {
		vec3 fres = spec_base_color + (vec3(1.0) - spec_base_color) * pow(1 - dot(incoming, n), 5);
		specular_selection = fres.x + fres.y + fres.z;
	}
	float sum = diffuse_selection + specular_selection;
	diffuse_selection /= sum;
	specular_selection /= sum;

	specular_selection = specular_selection * (1.0 - metalness) + metalness;
	specular_selection *= 1 - is_diffuse_chain;

	return diffuse_probability(incoming, n) * (1.0 - specular_selection) +
		ggx_probability(outgoing, n, -incoming, h, mat.roughness) * specular_selection;
}

vec3 sample_ggx(PBRMaterial mat,
                vec3        eye,
                vec3        n,
                vec2        xi,
                mat3        tangent_space,
                out float   probability)
{
	vec3 reflection = reflect(eye, n);
	probability     = 1.f;
	if (!is_dirac_pbr(mat)) {
		float a = mat.roughness;
		a *= a;
		float phi      = 2 * PI * xi.x;
		float cosTheta = sqrt((1 - xi.y) / (1 + (a * a - 1) * xi.y));
		float sinTheta = sqrt(1.f - cosTheta * cosTheta);
		vec3  h     = vec3(sinTheta * cos(phi), cosTheta, sinTheta * sin(phi));
		h           = tangent_space * h;
		reflection  = reflect(eye, h);
		probability = ggx_probability(reflection, n, -eye, h, mat.roughness);
	}
	return reflection;
}

vec3 sample_pbr(vec3        eye,
                vec3        n,
                mat3        tangent_space,
                vec3        xi,
                PBRMaterial mat,
                bool        is_path_start,
                inout vec3  brdf,
                inout float probability,
                inout int   is_diffuse_chain)
{
	float metalness = mat.metalness;
	vec3  albedo    = mat.albedo.rgb;
	float ggx_probability = 1.0;
	vec3  newdir = sample_ggx(mat, eye, n, xi.xy, tangent_space, ggx_probability);
	float diffuse_selection  = albedo.x + albedo.y + albedo.z;
	float specular_selection = mat.specular;
	vec3  fres               = vec3(0.0);
	vec3  h                  = vec3(0.0);
	vec3  spec_base_color    = mix(vec3(mat.specular), albedo, metalness);

	if (specular_selection > 0) {
		h                  = normalize(-eye + newdir);
		fres               = fresnel(h, newdir, spec_base_color);
		specular_selection = fres.x + fres.y + fres.z;
	}
	float sum = diffuse_selection + specular_selection;
	diffuse_selection /= sum;
	specular_selection /= sum;

	specular_selection = specular_selection * (1.f - metalness) + metalness;

	bool is_spec = xi.z < specular_selection;

	float brdf_selection_prob = specular_selection;
	if (is_path_start) {
		is_diffuse_chain = is_spec ? 0 : 1;
	} else {
		if (is_diffuse_chain == 1) {
			is_spec             = false;
			brdf_selection_prob = 0;
		}
	}
	
	if (is_spec) {
		if (ggx_probability > 0.0) {
			float ggx_value = cook_torrance(-newdir, n, eye, mat.roughness);
			brdf            = fres * ggx_value;
		} else {
			brdf = vec3(0.0);
		}
		probability *= ggx_probability;
		probability *= brdf_selection_prob;
	} else if (diffuse_selection > 0) {
		newdir = tangent_space * cosineHemisphere(xi.xy);
		brdf_selection_prob = (1.0 - brdf_selection_prob);
		probability *= diffuse_probability(-newdir, n);
		probability *= brdf_selection_prob;
		brdf = albedo / PI;
		if (specular_selection > 0) {
			h    = normalize(-eye + newdir);
			fres = fresnel(h, newdir, spec_base_color);
			brdf *= (vec3(1.0) - fres);
		}
	} else {
		newdir = vec3(0.0);
	}

	return newdir;
}

#endif // SAMPLING_H
