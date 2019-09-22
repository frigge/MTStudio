#version 450
#extension GL_ARB_separate_shader_objects : enable

layout (location = 0) out vec4 outdiffuse;

layout (location = 0) in vec4 inPosition;
layout (location = 1) in vec4 inNormal;

layout (binding = 0) uniform UniformBufferObject {
	mat4 model;
	mat4 view;
	mat4 proj;
} ubo;

// layout (binding = 3) uniform TextureIndices {
// 	ivec4 albedo[64];
// 	ivec4 specular[64];
// }
// textureIndices;

void main()
{
	outdiffuse = vec4(vec3(max(0, dot(inNormal, ubo.view[2]))), 1);
}
