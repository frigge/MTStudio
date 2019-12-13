#version 460

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec3 inColor;

layout (binding = 0) uniform UniformBufferObject {
	mat4 model;
	mat4 view;
	mat4 proj;
} ubo;

layout(location=0) out vec3 color;

void main()
{
	mat4 vp          = ubo.proj * ubo.view;
	vec4 outPosition = ubo.model * vec4(inPosition, 1);
	color            = inColor;
	gl_Position      = vp * outPosition;
	gl_PointSize = 3.f;
}
