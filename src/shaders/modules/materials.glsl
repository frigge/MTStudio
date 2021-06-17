#ifndef MATERIALS_MODULE
#define MATERIALS_MODULE

#include "shading.glsl"

Material get_material(uint idx)
{
	return Material(albedo[idx].rgb, roughness[idx]);
}


PBRMaterial get_pbr_material(vec2 txUV, uint materialIdx, float lod)
{
	Material mat = get_material(materialIdx);
	PBRMaterial pbr_mat;
	pbr_mat.albedo = vec4(mat.albedo, 1);

	TextureIdx txIdx = textureIdx[materialIdx];
	if (txIdx.albedo < ~0u)
		pbr_mat.albedo = pow(textureLod(textures[txIdx.albedo], txUV, lod), vec4(vec3(2.2), 1));

	pbr_mat.specular  = pow(specular[materialIdx], 2.2);
	pbr_mat.roughness = mat.roughness;
	pbr_mat.metalness = 0;
	pbr_mat.occlusion = 0.f;
	if (txIdx.specular < ~0) {
		vec4 pbr = textureLod(textures[txIdx.specular], txUV, lod);
		pbr_mat.occlusion = pbr.r;
		pbr_mat.roughness = pbr.g;
		pbr_mat.metalness = pbr.b;
	}

	return pbr_mat;
}

PBRMaterial get_pbr_material(vec2 txUV, uint materialIdx)
{
	Material mat = get_material(materialIdx);
	PBRMaterial pbr_mat;
	pbr_mat.albedo = vec4(mat.albedo, 1);

	TextureIdx txIdx = textureIdx[materialIdx];
	if (txIdx.albedo < ~0u)
		pbr_mat.albedo = pow(texture(textures[txIdx.albedo], txUV), vec4(vec3(2.2), 1));

	// pbr_mat.specular  = vec3(pow(specularity[materialIdx], 2.2));
	pbr_mat.specular  = pow(specular[materialIdx], 2.2);
	pbr_mat.roughness = mat.roughness;
	pbr_mat.metalness = 0;
	pbr_mat.occlusion = 0.f;
	if (txIdx.specular < ~0) {
		vec4 pbr = texture(textures[txIdx.specular], txUV);
		pbr_mat.occlusion = pbr.r;
		pbr_mat.roughness = pbr.g;
		pbr_mat.metalness = pbr.b;
	}

	return pbr_mat;
}

#endif //MATERIALS_MODULE
