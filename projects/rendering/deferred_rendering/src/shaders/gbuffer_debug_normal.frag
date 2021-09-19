#version 450
#extension GL_ARB_separate_shader_objects : enable

layout (location = 0) out vec4 outNormal;
layout (location = 1) out vec4 outNormal2;

layout (location = 0) in vec4 inPosition;
layout (location = 1) in vec4 inNormal;
layout (location = 2) in vec2 inUV;
layout (location = 3) flat in int inDrawID;

void main() {
	outNormal   = vec4(inNormal.xyz, 1.0);
	outNormal2   = vec4(inPosition.xyz, 1.0);
}
