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

#endif //MATERIAL_INPUTS_MODULE
