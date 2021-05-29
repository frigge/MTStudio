#ifndef MATERIAL_INPUTS_MODULE
#define MATERIAL_INPUTS_MODULE

#ifndef MATERIAL_INPUTS_BINDING_SET
#define MATERIAL_INPUTS_BINDING_SET 0
#endif

#include "modules/shading.glsl"

layout (set = MATERIAL_INPUTS_BINDING_SET, binding = 0) buffer MatType {
	uint mat_type[];
};

layout (set = MATERIAL_INPUTS_BINDING_SET, binding = 1) buffer Albedo {
	vec4 albedo[];
};

layout (set = MATERIAL_INPUTS_BINDING_SET, binding = 2) buffer Specular {
	float specular[];
};

layout (set = MATERIAL_INPUTS_BINDING_SET, binding = 3) buffer Roughness {
	float roughness[];
};

layout (set = MATERIAL_INPUTS_BINDING_SET, binding = 4) buffer Metalness {
	float metalness[];
};

layout (set = MATERIAL_INPUTS_BINDING_SET, binding = 5) buffer Occlusion {
	float occlusion[];
};

struct TextureIdx
{
	uint albedo;
	uint specular;
};

layout (set = MATERIAL_INPUTS_BINDING_SET, binding = 6) buffer TextureIndices {
	TextureIdx textureIdx[];
};

layout(set = MATERIAL_INPUTS_BINDING_SET, binding = 7)  uniform sampler2D albedoTx[256];
layout(set = MATERIAL_INPUTS_BINDING_SET, binding = 8) uniform sampler2D specularTx[256];

struct Material
{
	vec3  albedo;
	float roughness;
};

Material get_material(uint idx)
{
	return Material(albedo[idx].rgb, roughness[idx]);
}

struct PBRMaterial
{
	vec3  albedo;
	float specular;
	float roughness;
	float metalness;
	float occlusion;
};

PBRMaterial get_pbr_material(vec2 txUV, uint materialIdx)
{
	Material mat = get_material(materialIdx);
	PBRMaterial pbr_mat;
	pbr_mat.albedo = mat.albedo;

	TextureIdx txIdx = textureIdx[materialIdx];
	if (txIdx.albedo < ~0u)
		pbr_mat.albedo = pow(texture(albedoTx[txIdx.albedo], txUV).rgb, vec3(2.2));

	pbr_mat.specular  = specular[materialIdx];
	pbr_mat.roughness = mat.roughness;
	pbr_mat.metalness = metalness[materialIdx];
	pbr_mat.occlusion = occlusion[materialIdx];
	if (txIdx.specular < ~0) {
		vec4 pbr = texture(specularTx[txIdx.specular], txUV);
		pbr_mat.occlusion = pbr.r;
		pbr_mat.roughness = pbr.g;
		pbr_mat.metalness = pbr.b;
	}

	return pbr_mat;
}

vec3 compute_shading(PBRMaterial mat, vec3 light, vec3 eye, vec3 n)
{
	vec3 h = normalize(-eye + -light);

	float specular = cook_torrance(light, n, eye, mat.roughness).r;

	float diffuse = lambert(light, n);

	vec3 dielectric_fres = fresnel(h, -eye, vec3(mat.specular));
	vec3 dielectric_shading = (1.f - dielectric_fres) * diffuse * mat.albedo + specular * dielectric_fres;
	vec3 electric_fres = fresnel(h, -eye, mat.albedo);
	vec3 electric_shading = specular * electric_fres;

	vec3 shading = mix(dielectric_shading, electric_shading, mat.metalness);
	return shading;
}

#endif //MATERIAL_INPUTS_MODULE
