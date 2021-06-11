#ifndef SHADING_H
#define SHADING_H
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

struct Material
{
	vec3  albedo;
	float roughness;
};

struct PBRMaterial
{
	vec3  albedo;
	float specular;
	float roughness;
	float metalness;
	float occlusion;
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
	float alpha2 = roughness * roughness;
	float alpha4 = alpha2 * alpha2;

	// float alpha4 = roughness;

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

mat3 localCoords(vec3 n, vec3 eye)
{
	vec3 y = n;
	vec3 x = normalize(cross(y, eye));
	vec3 z = normalize(cross(y, x));

	return mat3(x, y, z);
}

vec3 polarToTangent(float cosTheta, float sinTheta, float cosPhi, float sinPhi)
{
	return vec3(sinTheta * cosPhi, cosTheta, sinTheta * sinPhi);
}

mat3 get_tangent_space(vec3 tangent, vec3 n)
{
	vec3 bitangent = normalize(cross(tangent, n));
	mat3 tangentTrans = mat3(-bitangent, -tangent, n);
	return tangentTrans;
}

vec3 cosineHemisphere(vec3 orientation, vec3 eye, vec2 xi)
{
	float phi      = 2 * PI * xi.x;
	float cosTheta = sqrt(xi.y);

	vec3 localdir =
	    polarToTangent(cosTheta, sqrt(1.f - xi.y), cos(phi), sin(phi));

	mat3 local = localCoords(orientation, eye);
	vec3 ret   = local * localdir;

	return ret;
}

float cook_torrance(vec3 l, vec3 n, vec3 eye, float roughness)
{
	if (roughness < 0.0001f) return 1.f;
	vec3 v = normalize(-eye);
	l =  normalize(-l);
	n = normalize(n);
	if (dot(n, v) < 0) n = n * -1;
	float ndotv = max(0, dot(n, v));
	float ndotl = max(0, dot(n, l));
	if (ndotl < 0.0001) return 0.f;
	float d = ggx(l, n, v, roughness);
	float g = geometric(ndotv, ndotl, roughness);
	float ret   = d * g / (4.f * ndotl * ndotv);
	ret = max(0, ret);
	return ret;
}

vec3 compute_shading(PBRMaterial mat, Light directionalLight, vec3 n, vec3 eye) 
{
	vec3 h = normalize(-eye + -directionalLight.dir.xyz);

	vec3 reflection = reflect(eye, n);

	float specular =
	    cook_torrance(directionalLight.dir.xyz, n, eye, mat.roughness).r;

	float diffuse = lambert(directionalLight.dir.xyz, n);

	vec3 dielectric_fres = fresnel(h, -eye, vec3(mat.specular));
	vec3 dielectric_shading = (1.f - dielectric_fres) * diffuse * mat.albedo + specular * dielectric_fres;
	vec3 electric_fres = fresnel(h, -eye, mat.albedo);
	vec3 electric_shading = specular * electric_fres;

	vec3 shading = mix(dielectric_shading, electric_shading, mat.metalness);
	shading *= directionalLight.color;
	return shading;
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

// vec3 sample_pbr(const uint32_t      s,
//                 const vec3          eye,
//                 const HitInfo       hit,
//                 random::ScatterType scatter_type,
//                 vec3 *              brdf,
//                 float *             probability)
// {
// 	int i = blockDim.x * blockIdx.x + threadIdx.x;

// 	const uint32_t prev_dims =
// 	    1 + random::N_PATH_VERTEX_DIMENSIONS * state.vertex;
// 	float xi0 =
// 	    sr::getFloat(state.rnd, prev_dims + random::dim_theta(scatter_type), s);
// 	float xi1 =
// 	    sr::getFloat(state.rnd, prev_dims + random::dim_phi(scatter_type), s);

// 	vec3 newdir = s_ggx(scene, hit, eye, xi0, xi1, probability);

// 	auto  albedo             = getAlbedo(scene, hit);
// 	auto  specular           = getSpecularPBR(scene, hit);
// 	auto  metallness         = getMetallness(scene, hit);
// 	float diffuse_selection  = albedo.x + albedo.y + albedo.z;
// 	float specular_selection = specular;
// 	vec3  fres{0};
// 	vec3  h{0};
// 	vec3  spec_base_color = mix(glm::vec3(specular), albedo, metallness);

// 	if (specular_selection > 0) {
// 		h                  = normalize(-eye + newdir);
// 		fres               = fresnel(scene, hit, h, newdir, spec_base_color);
// 		specular_selection = fres.x + fres.y + fres.z;
// 	}
// 	float sum = diffuse_selection + specular_selection;
// 	diffuse_selection /= sum;
// 	specular_selection /= sum;

// 	specular_selection = specular_selection * (1.f - metallness) + metallness;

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

// 	return newdir;
// }

#ifdef MATERIAL_INPUTS_BINDING_SET
#endif

#endif // SHADING_H
