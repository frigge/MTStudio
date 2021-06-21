#version 450
#extension GL_ARB_separate_shader_objects : enable

layout (location = 0) out vec4 outdiffuse;

layout (location = 0) in vec3 inPosition;
layout (location = 1) in vec3 inNormal;

#include "modules/common_inputs.glsl"

struct PointLight
{
	vec4 pos;
	vec4 color;
};

layout (binding = 3) buffer Lights {
	PointLight lights[];
};

//@EXERCISE_FN 06
void main()
{
	vec4 normal = vec4(inNormal, 0);
	mat4 normalMat = inverse(transpose(vp.view));
	outdiffuse = vec4(0, 0, 0, 1);
	//TODO implement a simple blinn-phong based plastic shader and
	//store the result in 'outdiffuse'. For debugging purposes, you
	//can start out with something rather simple and improve from
	//there.
	//@EXERCISE
	// vec4 viewLight = vec4(
	//     vec3(max(0, dot(normalMat * normal, vec4(0, 0, 1, 0)))) * 0.1, 1);
	// outdiffuse = viewLight;
	for (int i = 0; i < commonState.numLights; ++i) {
		vec3 lightDir = (normalMat * normalize(vec4(lights[i].pos.xyz, 1) -
		                                       vec4(inPosition, 1)))
		                    .xyz;
		vec4 directionalLight =
		    vec4(vec3(max(0, dot((normalMat * normal).xyz, lightDir))), 0);
		outdiffuse += directionalLight;
	}
	//<==
}
