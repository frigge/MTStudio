#version 450

#extension GL_ARB_viewport_array : enable

// TODO find a way around having a hard-coded number of invocations here...
layout (triangles, invocations = 16) in;
layout (triangle_strip, max_vertices = 3) out;
layout (push_constant) uniform ViewportOffset {
	int offsetIdx;
};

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

struct Viewport {
	mat4 view;
	mat4 proj;
};

layout(set = 2, binding = 1) buffer Viewports {
	ivec2 numSplits;
	ivec2 viewportSize;
	Viewport viewports[];
};


void main(void)
{
	if(gl_InvocationID + offsetIdx < numSplits.x * numSplits.y) {
		mat4 viewproj = viewports[gl_InvocationID + offsetIdx].proj * viewports[gl_InvocationID + offsetIdx].view;
		for (int i = 0; i < gl_in.length(); i++) {

			gl_Position = viewproj * gl_in[i].gl_Position;

			outPosition = inPosition[i];
			outNormal    = inNormal[i];
			outTangent    = inTangent[i];
			outUVs        = inUV[i];
			outDrawID    = inDrawID[i];

			// Set the viewport index that the vertex will be emitted to
			gl_ViewportIndex = gl_InvocationID;
			gl_PrimitiveID = gl_PrimitiveIDIn;
			EmitVertex();
		}
		EndPrimitive();
	}
}
