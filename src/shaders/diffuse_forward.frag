#version 450
#extension GL_ARB_separate_shader_objects : enable

layout (location = 0) out vec4 outdiffuse;
layout (location = 0) in vec2 uv;

layout (binding = 0) uniform UniformBufferObject {
	mat4 model;
	mat4 view;
	mat4 proj;
} ubo;

layout (binding = 1) uniform sampler2D normalTx;
layout (binding = 2) uniform sampler2D lightVisibilityTx;

layout (binding = 1, r8) uniform image2D light_visibility;

void main()
{
	vec4 normal = vec4(texture(normalTx, uv).xyz, 0);
	vec4 lightDir  = vec4(-1, -1, 0, 0);
	mat4 normalMat = inverse(transpose(ubo.view));
	vec4 viewLight = vec4(
	    vec3(max(0, dot(normalMat * normal, vec4(0, 0, 1, 0)))) * 0.1, 1);
	vec4 directionalLight =
	    vec4(vec3(max(0, dot(normal, -lightDir))) * 0.8, 1);

	float isLightVisible = texture(lightVisibilityTx, uv).r;
	outdiffuse = viewLight + directionalLight * isLightVisible;
	// outdiffuse = viewLight + directionalLight;
}
