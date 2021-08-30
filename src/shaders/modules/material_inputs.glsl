#ifndef MATERIAL_INPUTS_MODULE
#define MATERIAL_INPUTS_MODULE

#ifndef MATERIAL_INPUTS_BINDING_SET
#define MATERIAL_INPUTS_BINDING_SET 0
#endif

#include "materials.glsl"

layout (set = MATERIAL_INPUTS_BINDING_SET, binding = 0) buffer MaterialType {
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

struct TextureIdx
{
	uint albedo;
	uint specular;
	uint roughness;
	uint normal;
	uint emit;
};

layout (set = MATERIAL_INPUTS_BINDING_SET, binding = 5) buffer TextureIndices {
	TextureIdx textureIdx[];
};

layout(constant_id = 0) const int TEXTURE_ARRAY_SIZE = 512;
layout(set = MATERIAL_INPUTS_BINDING_SET, binding = 6) uniform sampler2D textures[TEXTURE_ARRAY_SIZE];

PBRMaterial get_pbr_material(vec2 txUV, uint materialIdx, float lod)
{
	PBRMaterial mat;
	mat.albedo = vec4(albedo[materialIdx].rgb, 1);
	TextureIdx txIdx = textureIdx[materialIdx];
	if (txIdx.albedo < ~0u)
		mat.albedo = pow(textureLod(textures[txIdx.albedo], txUV, lod),
		                 vec4(vec3(2.2), 1));

	mat.specular  = pow(specular[materialIdx], 2.2);
	mat.roughness = roughness[materialIdx];
	mat.metalness = 0;
	mat.occlusion = 0.f;
	if (txIdx.specular < ~0) {
		vec4 pbr = textureLod(textures[txIdx.specular], txUV, lod);
		mat.occlusion = pbr.r;
		mat.roughness = pbr.g;
		mat.metalness = pbr.b;
	}

	return mat;
}

PBRMaterial get_pbr_material(vec2 txUV, uint materialIdx)
{
	PBRMaterial mat;
	mat.albedo = vec4(albedo[materialIdx].rgb, 1);

	TextureIdx txIdx = textureIdx[materialIdx];
	if (txIdx.albedo < ~0u)
		mat.albedo = pow(texture(textures[txIdx.albedo], txUV), vec4(vec3(2.2), 1));

	mat.specular  = pow(specular[materialIdx], 2.2);
	mat.roughness     = roughness[materialIdx];
	mat.metalness = 0;
	mat.occlusion = 0.f;
	if (txIdx.specular < ~0) {
		vec4 pbr = texture(textures[txIdx.specular], txUV);
		mat.occlusion = pbr.r;
		mat.roughness = pbr.g;
		mat.metalness = pbr.b;
	}

	return mat;
}

#endif //MATERIAL_INPUTS_MODULE
