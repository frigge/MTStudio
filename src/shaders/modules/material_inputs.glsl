#ifndef MATERIAL_INPUTS_MODULE
#define MATERIAL_INPUTS_MODULE

#ifndef MATERIAL_INPUTS_BINDING_SET
#define MATERIAL_INPUTS_BINDING_SET 0
#endif

layout (set = MATERIAL_INPUTS_BINDING_SET, binding = 0) buffer Albedo {
	vec4 albedo[];
};

layout (set = MATERIAL_INPUTS_BINDING_SET, binding = 1) buffer Roughness {
	float roughness[];
};

layout (set = MATERIAL_INPUTS_BINDING_SET, binding = 2) buffer Specular {
	float specular[];
};

struct TextureIdx
{
	uint albedo;
	uint specular;
};
	
layout (set = MATERIAL_INPUTS_BINDING_SET, binding = 3) buffer TextureIndices {
	TextureIdx textureIdx[];
};

layout(set = MATERIAL_INPUTS_BINDING_SET, binding = 4)  uniform sampler2D albedoTx[256];
layout(set = MATERIAL_INPUTS_BINDING_SET, binding = 5) uniform sampler2D specularTx[256];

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

	pbr_mat.specular  = pow(0.4, 2.2);
	pbr_mat.roughness = mat.roughness;
	pbr_mat.metalness = 0;
	pbr_mat.occlusion = 0.f;
	if (txIdx.specular < ~0) {
		vec4 pbr = texture(specularTx[txIdx.specular], txUV);
		pbr_mat.occlusion = pbr.r;
		pbr_mat.roughness = pbr.g;
		pbr_mat.metalness = pbr.b;
	}

	return pbr_mat;
}

#endif //MATERIAL_INPUTS_MODULE
