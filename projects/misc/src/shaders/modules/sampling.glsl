#ifndef SAMPLING_H
#define SAMPLING_H

#include "modules/shading.glsl"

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

// float pbr_probability(Scene scene, const HitInfo &hit, vec3 eye, vec3 dir)
// {
// 	int   i                  = blockDim.x * blockIdx.x + threadIdx.x;
// 	auto  albedo             = getAlbedo(scene, hit);
// 	auto  specular           = getSpecularPBR(scene, hit);
// 	auto  metallness         = getMetallness(scene, hit);
// 	float diffuse_selection  = albedo.x + albedo.y + albedo.z;
// 	float specular_selection = specular;
// 	vec3  fres{0};
// 	vec3  h               = glm::normalize(-eye + dir);
// 	vec3  spec_base_color = mix(glm::vec3(specular), albedo, metallness);

// 	if (specular_selection > 0) {
// 		fres               = fresnel(scene, hit, h, dir, spec_base_color);
// 		specular_selection = fres.x + fres.y + fres.z;
// 	}
// 	float sum = diffuse_selection + specular_selection;
// 	diffuse_selection /= sum;
// 	specular_selection /= sum;

// 	specular_selection = specular_selection * (1.f - metallness) + metallness;

// 	float brdf_selection_prob{specular_selection};
// 	bool  is_diffuse_chain = state.diffuse_chain[i];
// 	if (is_diffuse_chain) { brdf_selection_prob = 0; }

// 	return diffuse_probability(hit, dir) * (1.f - brdf_selection_prob) +
// 	       ggx_probability(scene, hit, h) * brdf_selection_prob;
// }

vec3 sample_ggx(
    vec3 eye, vec3 n, vec2 xi, float roughness, out float probability)
{
	vec3 reflection = reflect(eye, n);
	probability     = 1.f;
	if (roughness > 0.0001f) {
		float a = roughness;
		a *= a;
		float phi      = 2 * PI * xi.x;
		float cosTheta = sqrt((1 - xi.y) / (1 + (a * a - 1) * xi.y));
		float sinTheta = sqrt(1.f - cosTheta * cosTheta);
		vec3  h     = vec3(sinTheta * cos(phi), cosTheta, sinTheta * sin(phi));
		mat3  local = localCoords(n, eye);
		h           = local * h;
		reflection  = eye - (2.f * (dot(eye, h)) * h);
		probability = ggx_probability(reflection, n, -eye, h, roughness);
	}
	return reflection;
}

vec3 sample_pbr(vec3        eye,
                vec3        n,
                vec2        xi,
                PBRMaterial mat,
                out vec3    brdf,
                out float   probability)
{
	vec3  newdir = sample_ggx(eye, n, xi, mat.roughness, probability);
	float diffuse_selection  = mat.albedo.x + mat.albedo.y + mat.albedo.z;
	float specular_selection = mat.specular;
	vec3  fres               = vec3(0);
	vec3  h                  = vec3(0);
	vec3  spec_base_color    = mix(vec3(mat.specular), mat.albedo.rgb, mat.metalness);

	if (specular_selection > 0) {
		h                  = normalize(-eye + newdir);
		fres               = fresnel(h, newdir, spec_base_color);
		specular_selection = fres.x + fres.y + fres.z;
	}
	float sum = diffuse_selection + specular_selection;
	diffuse_selection /= sum;
	specular_selection /= sum;

	specular_selection = mix(specular_selection, mat.metalness, mat.metalness);

	// 	bool is_spec =
	// 	    sr::getBool(state.rnd,
	// 	                specular_selection,
	// 	                prev_dims + random::dim_brdf_selection(scatter_type),
	// 	                s);

	// 	float brdf_selection_prob{specular_selection};
	// 	if (state.vertex == 0) {
	// 		state.diffuse_chain[i] = is_spec ? 0 : 1;
	// 	} else {
	// 		bool is_diffuse_chain = state.diffuse_chain[i];
	// 		if (is_diffuse_chain) {
	// 			is_spec             = false;
	// 			brdf_selection_prob = 0;
	// 		}
	// 	}
	// 	if (is_spec) {
	// 		brdf_selection_prob = specular_selection;
	// 		float ggx_value{1};
	// 		if (!isDiracPBR(scene, hit))
	// 			ggx_value =
	// 			    eval_ggx_cook_torrance_value(scene, hit, h, eye, newdir);
	// 		if (*probability > 0.f)
	// 			*brdf = fres * ggx_value;
	// 		else
	// 			*brdf = vec3(0);
	// 		*probability *= brdf_selection_prob;
	// 		// brdf = fres;
	// 	} else if (diffuse_selection > 0) {
	// 		newdir = scatter_diffuse(hit, eye, xi0, xi1, probability);
	// 		// debug_output[i] = vec3(glm::dot(-eye, hit.n));
	// 		brdf_selection_prob = (1.f - brdf_selection_prob);
	// 		*probability *= brdf_selection_prob;
	// 		*brdf = eval_diffuse(scene, hit, newdir);
	// 		if (specular_selection > 0) {
	// 			h    = normalize(-eye + newdir);
	// 			fres = fresnel(scene, hit, h, newdir, spec_base_color);
	// 			*brdf *= vec3(1) - fres;
	// 		}
	// 	} else {
	// 		newdir = vec3(0);
	// 	}

	return newdir;
}

#endif // SAMPLING_H
