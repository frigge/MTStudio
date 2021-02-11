#version 450
#extension GL_ARB_shader_draw_parameters : enable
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
layout(location = 5) out int  outViewport;

#include "modules/common_inputs.glsl"

//this is the contents of the transformation buffer we filled last time
layout (set = 1, binding = 1) buffer Transformation {
	mat4 trans[];
};

//@EXERCISE_FN 04
void main()
{
	outDrawID   = gl_DrawIDARB;

	mat4 model = trans[gl_DrawIDARB];

	outPosition = model * vec4(inPosition, 1);

	// Note: viewproj transformation happens in geometry stage
	gl_Position = outPosition;

	outNormal  = inverse(transpose(model)) * vec4(inNormal, 0);
	outTangent = inverse(transpose(model)) * vec4(inTangent, 0);

	vec2 uv     = vec2(inUVs.x, 1.f - inUVs.y);
	outUVs      = uv;
}
