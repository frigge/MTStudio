#version 450

#extension GL_ARB_viewport_array : enable

layout (triangles, invocations = 16) in;
layout (triangle_strip, max_vertices = 3) out;

layout(location = 0) in vec4 inPosition[];
layout(location = 1) in vec4 inNormal[];
layout(location = 2) in vec4 inTangent[];
layout(location = 3) in vec2 inUV[];
layout(location = 4) in int  inDrawID[];

layout(location = 0) out vec4 outPosition;
layout(location = 1) out vec4 outNormal;
layout(location = 2) out vec4 outTangent;
layout(location = 3) out vec2 outUVs;
layout(location = 4) out int  outDrawID;

#include "modules/common_inputs.glsl"

//gbuffer/desc; gbuffer/viewports is appended to that set
layout (set = 1, binding = 0) buffer Transformation {
	mat4 trans[];
};

struct Viewport {
	mat4 view;
	mat4 proj;
};

layout(set = 1, binding = 1) buffer Viewports {
	ivec2 viewportCount;
	ivec2 viewportSize;
	vec2 gridSize;
	Viewport viewports[];
};

layout (push_constant) uniform ViewportOffset {
	int offsetIdx;
};

void main()
{
	// uint idx = gl_InvocationID + offsetIdx;
	uint idx = gl_InvocationID;
	ivec2 vc = viewportCount;
	if(idx >= (vc.x * vc.y)) {
		return;
	}

	ivec2 coord = ivec2(int(idx % vc.x), int(idx / vc.x));
	vec2 uv = vec2(coord) / vec2(vc - 1) - 0.5;
	uv *= vec2(-1, 1);
	vec2 offset = uv * gridSize;

	for (int i = 0; i < gl_in.length(); i++) {
		gl_Position = vp.proj * ((vp.view * gl_in[i].gl_Position) + vec4(offset, 0, 0));
		// gl_Position = vp.proj * vp.view * gl_in[i].gl_Position;
		outPosition = inPosition[i];
		outNormal   = inNormal[i];
		outTangent  = inTangent[i];
		outUVs      = inUV[i];
		outDrawID   = inDrawID[i];

		gl_ViewportIndex = gl_InvocationID;
		gl_PrimitiveID   = gl_PrimitiveIDIn;
		EmitVertex();
	}
	EndPrimitive();
}
