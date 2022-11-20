#version 460
#extension GL_EXT_multiview : enable
#extension GL_ARB_shader_viewport_layer_array : enable

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec3 inTangent;
layout(location = 3) in vec2 inUVs;

layout(location = 0) out vec4 outPosition;
layout(location = 1) out vec4 outNormal;
layout(location = 2) out vec4 outTangent;
layout(location = 3) out vec2 outUVs;
layout(location = 4) out int  outDrawID;

#include "modules/common_inputs.glsl"

struct Viewport {
	mat4 view;
	mat4 proj;
};

//this is the contents of the transformation buffer we filled last time
layout (set = 1, binding = 0) buffer Transformation {
	mat4 trans[];
};
layout(set = 1, binding = 1) buffer Viewports {
	ivec2 viewportCount;
	ivec2 viewportSize;
	Viewport viewports[];
};

layout(set = 1, binding = 2) buffer ViewportGeneration {
	vec2 gridSize;
};

layout (push_constant) uniform ViewportOffset {
	int offsetIdx;
};
void main()
{
	outDrawID   = gl_DrawID;
	mat4 model  = trans[gl_DrawID];

	uint  idx   = gl_InstanceIndex + offsetIdx;
	ivec2 coord = ivec2(int(idx % viewportCount.x), int(idx / viewportCount.x));
	vec2  uv    = vec2(coord) / vec2(viewportCount - 1) - 0.5;
	uv *= vec2(-1, 1);
	vec2 offset = uv * gridSize;

	outPosition = model * vec4(inPosition, 1);

	// gl_ViewportIndex = gl_InstanceIndex;

	// Note: viewproj transformation happens in geometry stage
	gl_Position = outPosition;
	// gl_Position = vp.proj * ((vp.view * outPosition) + vec4(offset, 0, 0));

	outNormal  = inverse(transpose(model)) * vec4(inNormal, 0);
	outTangent = inverse(transpose(model)) * vec4(inTangent, 0);
	outUVs     = vec2(inUVs.x, 1.f - inUVs.y);
}
