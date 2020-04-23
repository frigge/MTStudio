#version 450
#extension GL_ARB_shader_draw_parameters : enable

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUVs;

layout(location = 0) out vec4 outPosition;
layout(location = 1) out vec4 outNormal;
layout(location = 2) out vec2 outUVs;
layout(location = 3) out int  outDrawID;

#include "modules/common_inputs.glsl"

layout (binding = 2) buffer Transformation {
	mat4 trans[];
};

#define VERTEX
#include "modules/random.glsl"

void main()
{
	outDrawID   = gl_DrawIDARB;

	uint seed = wang_hash(commonState.s);

	mat4 viewproj = vp.proj * vp.view;
	mat4 model    = trans[gl_DrawIDARB];

	outPosition = model * vec4(inPosition, 1);
	gl_Position = viewproj * outPosition;

	outNormal   = inverse(transpose(model)) * vec4(inNormal, 0);
	vec2 uv     = vec2(inUVs.x, 1.f - inUVs.y);
	outUVs      = uv;
}
