#version 450

#extension GL_ARB_viewport_array : enable

layout (triangles, invocations = 16) in;
layout (triangle_strip, max_vertices = 3) out;

layout(location = 0) in vec3 inPosition[];
layout(location = 1) in vec3 inNormal[];
layout(location = 2) in vec3 inTangent[];
layout(location = 3) in vec2 inUV[];
layout(location = 4) in int  inDrawID[];

layout(location = 0) out vec3 outPosition;
layout(location = 1) out vec3 outNormal;
layout(location = 2) out vec3 outTangent;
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
};

#ifdef CUSTOM_VIEWPORTS
layout(set = 1, binding = 2) buffer ViewProjections {
	Viewport custom_vps[];
};
#endif //CUSTOM_VIEWPORTS

layout (push_constant) uniform ViewportOffset {
	int offsetIdx;
};

vec2 compute_grid_offset(uint idx)
{
	ivec2 coord = ivec2(int(idx % viewportCount.x), int(idx / viewportCount.x));
	vec2 uv = vec2(coord) / vec2(viewportCount - 1) - 0.5;
	if (viewportCount.x < 2) uv.x = 0;
	if (viewportCount.y < 2) uv.y = 0;
	uv *= vec2(-1, 1);
	return uv * gridSize;
}

void main()
{
	// uint idx = gl_InvocationID + offsetIdx;
	uint idx = gl_InvocationID;
	if(idx >= (viewportCount.x * viewportCount.y)) {
		return;
	}

#ifndef CUSTOM_VIEWPORTS
	vec2 offset = compute_grid_offset(idx);
#else
	vec2 offset = vec2(0);
#endif

	for (int i = 0; i < gl_in.length(); i++) {
#ifdef CUSTOM_VIEWPORTS
		//mat4 view = vp.view * custom_vps[i].view;
		//mat4 view = custom_vps[i].view;
		mat4 view = vp.view;
		mat4 proj = vp.proj;
		//mat4 proj = custom_vps[i].proj;
#else
		mat4 view = vp.view;
		mat4 proj = vp.proj;
#endif // CUSTOM_VIEWPORTS
		gl_Position = proj * ((view * vec4(inPosition[i], 1)) + vec4(offset, 0, 0));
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
