#version 450
#extension GL_ARB_separate_shader_objects : enable

layout (location = 0) out vec4 outdiffuse;

//TODO get the interpolated positions and normals from the vertex shader
//@EXERCISE
layout (location = 0) in vec3 inPosition;
layout (location = 1) in vec3 inNormal;
// <==

layout (binding = 0) uniform UniformBufferObject {
	mat4 view;
	mat4 proj;
} vp;

void main()
{
	vec4 normal = vec4(inNormal, 0);
	vec4 lightDir  = vec4(-1, -1, 0, 0);
	mat4 normalMat = inverse(transpose(vp.view));
	vec4 viewLight = vec4(
	    vec3(max(0, dot(normalMat * normal, vec4(0, 0, 1, 0)))) * 0.1, 1);
	vec4 directionalLight =
	    vec4(vec3(max(0, dot(normal, -lightDir))) * 0.8, 1);

	outdiffuse = viewLight + directionalLight;
}
