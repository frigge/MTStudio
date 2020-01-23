#version 450
#extension GL_ARB_separate_shader_objects : enable

#define FRAGMENT
#include "modules/random.glsl"

layout (location = 0) out vec4 outPosition;
layout (location = 1) out vec4 outNormal;
layout (location = 2) out vec4 outColor;

layout (location = 0) in vec4 inPosition;
layout (location = 1) in vec4 inNormal;
layout (location = 2) in vec2 inUVs;
layout (location = 3) flat in int  inDrawID;

layout (binding = 0) uniform UniformBufferObject {
	mat4 model;
	mat4 view;
	mat4 proj;
} ubo;

void main() {
	outPosition = vec4(inPosition.xyz, 1.0);
	outNormal   = vec4(inNormal.xyz, 1.0);
	outColor    = vec4(randFloat(inDrawID), randFloat(inDrawID + 1), randFloat(inDrawID + 2), 1);
}
