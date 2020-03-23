#version 460

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;

layout (binding = 0) uniform UniformBufferObject {
	mat4 view;
	mat4 proj;
} vp;

void main()
{
	mat4 viewproj    = vp.proj * vp.view;
	vec4 outPosition = vec4(inPosition, 1);
	gl_Position      = viewproj * outPosition;
}
