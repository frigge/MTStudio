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
	uint roughness;
	uint normal;
	uint emit;
};
	
layout (set = MATERIAL_INPUTS_BINDING_SET, binding = 3) buffer TextureIndices {
	TextureIdx textureIdx[];
};

layout(constant_id = 0) const int TEXTURE_ARRAY_SIZE = 512;
layout(set = MATERIAL_INPUTS_BINDING_SET, binding = 4) uniform sampler2D textures[TEXTURE_ARRAY_SIZE];

#endif //MATERIAL_INPUTS_MODULE
