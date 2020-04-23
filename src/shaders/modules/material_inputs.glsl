#ifndef MATERIAL_INPUTS_MODULE
#define MATERIAL_INPUTS_MODULE

#ifndef MATERIAL_INPUTS_BINDING_OFFSET
#define MATERIAL_INPUTS_BINDING_OFFSET 0
#endif

layout (binding = MATERIAL_INPUTS_BINDING_OFFSET) buffer Albedo {
	vec4 albedo[];
};

layout (binding = MATERIAL_INPUTS_BINDING_OFFSET + 1) buffer Roughness {
	float roughness[];
};

layout (binding = MATERIAL_INPUTS_BINDING_OFFSET + 2) buffer TextureIndices {
	int albedoIdx[];
	int specularIdx[];
};

struct Material
{
	vec3  albedo;
	float roughness;
};

Material get_material(uint idx)
{
	return Material(albedo[idx].rgb, roughness[idx]);
}

#endif //MATERIAL_INPUTS_MODULE
