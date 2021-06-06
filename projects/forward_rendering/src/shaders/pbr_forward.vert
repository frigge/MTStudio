#version 450
#extension GL_ARB_shader_draw_parameters : enable

layout (location = 0) in vec3 inPosition;
layout (location = 1) in vec3 inNormal;
layout (location = 2) in vec3 inTangent;
layout (location = 3) in vec2 inUV;

layout (location = 0) out vec3 outPosition;
layout (location = 1) out vec3 outNormal;
layout (location = 2) out vec2 outUV;
layout (location = 3) out int  outDrawID;

layout (binding = 0) uniform UniformBufferObject {
	mat4 view;
	mat4 proj;
} vp;

layout (binding = 2) buffer Transformation {
	mat4 trans[];
};

#define MATERIAL_INPUTS_BINDING_SET 1
#include "modules/material_inputs.glsl"

void main()
{
	outDrawID = gl_DrawIDARB;

	mat4 model = trans[gl_DrawIDARB];
	mat4 normalMat = inverse(transpose(vp.view * model));
	outPosition   = (vp.view * model * vec4(inPosition, 1)).xyz;
	outNormal     = (normalMat * vec4(inNormal, 0)).xyz;
	outUV         = inUV;
	gl_Position   = vp.proj * vec4(outPosition, 1);
}
