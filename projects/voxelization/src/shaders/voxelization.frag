#version 450
#extension GL_ARB_separate_shader_objects : enable

layout (location = 0) in vec3 inPosition;
layout (location = 0) out vec4 outdiffuse;

//@EXERCISE_FN 06
void main()
{
	outdiffuse = vec4(inPosition, 1);
}
