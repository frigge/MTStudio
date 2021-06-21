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
	uint roughness;
	uint normal;
	uint emit;
};

layout (set = MATERIAL_INPUTS_BINDING_SET, binding = 6) buffer TextureIndices {
	TextureIdx textureIdx[];
};

layout(constant_id = 0) const int TEXTURE_ARRAY_SIZE = 512;
layout(set = MATERIAL_INPUTS_BINDING_SET, binding = 4) uniform sampler2D textures[TEXTURE_ARRAY_SIZE];

#endif //MATERIAL_INPUTS_MODULE
