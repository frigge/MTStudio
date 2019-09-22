#version 450
#extension GL_ARB_shader_draw_parameters : enable

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;

layout(location = 0) out vec4 outPosition;
layout(location = 1) out vec4 outNormal;

layout (binding = 0) uniform UniformBufferObject {
	mat4 model;
	mat4 view;
	mat4 proj;
} ubo;

layout(set = 1, binding = 0) uniform Settings {
	float surface_offset;
} settings;

// layout (binding = 3) uniform TextureIndices {
// 	ivec4 albedo[64];
// 	ivec4 specular[64];
// };

void main()
{
	mat4 vp     = ubo.proj * ubo.view;
	vec3 pos = inPosition + inNormal * settings.surface_offset;
	outPosition = ubo.model * vec4(pos, 1);
	outNormal   = inverse(transpose(ubo.model)) * vec4(inNormal, 0);
	gl_Position = vp * outPosition;
}
