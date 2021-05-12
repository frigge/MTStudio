#version 450
#extension GL_ARB_separate_shader_objects : enable

layout (location = 0) out vec4 output_color;

layout (location = 0) in vec3 inPosition;
layout (location = 1) in vec3 inNormal;

void main()
{
	if(abs(inPosition.x) > 1 || abs(inPosition.y) > 1 || abs(inPosition.z - 0.5) > 0.5) {
		output_color = vec4(0,0,0,1);
	}
	else {
		output_color = vec4(inNormal * 0.5 + 0.5, 1);
	}
}
