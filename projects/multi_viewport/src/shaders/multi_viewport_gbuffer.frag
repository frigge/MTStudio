#version 450
#extension GL_ARB_separate_shader_objects : enable

layout (location = 0) out vec4 outPosition;
layout (location = 1) out vec4 outNormal;
layout (location = 2) out vec4 outTangent;
layout (location = 3) out vec4 outUV;
layout (location = 4) out uint objectidx;
layout (location = 5) out vec4 outRayOrigin;
layout (location = 6) out vec4 outRayDirection;

layout (location = 0) in vec4 inPosition;
layout (location = 1) in vec4 inNormal;
layout (location = 2) in vec4 inTangent;
layout (location = 3) in vec2 inUV;
layout (location = 4) flat in int inDrawID;

#define FRAGMENT
#include "modules/random.glsl"

#include "modules/common_inputs.glsl"

struct Viewport {
	mat4 view;
	mat4 proj;
};

layout(set = 1, binding = 0) buffer Viewports {
	ivec2 numSplits;
	ivec2 viewportSize;
	Viewport viewports[];
};

struct TextureIdx
{
	uint albedo;
	uint specular;
};

void main() {

	outPosition = vec4(inPosition.xyz, 1.0);
	outNormal   = vec4(normalize(inNormal.xyz), 1.0);
	outTangent  = vec4(normalize(inTangent.xyz), 1.0);
	objectidx   = inDrawID + 1;
	outUV       = vec4(inUV, vec2(1));

	outRayOrigin    = viewports[gl_ViewportIndex].view[3];
	outRayDirection = viewports[gl_ViewportIndex].view[2];
}
