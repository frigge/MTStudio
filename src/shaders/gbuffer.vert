#version 450
#extension GL_ARB_shader_draw_parameters : enable

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUVs;

layout(location = 0) out vec4 outPosition;
layout(location = 1) out vec4 outNormal;
layout(location = 2) out vec2 outUVs;
layout(location = 3) out int  outDrawID;

layout (binding = 0) uniform UniformBufferObject {
	mat4 model;
	mat4 view;
	mat4 proj;
} ubo;

layout (binding = 1) buffer Transformation {
	mat4 trans[];
};

void main()
{
	outDrawID   = gl_DrawIDARB;
	mat4 vp     = ubo.proj * ubo.view;
	mat4 model  = ubo.model * trans[gl_DrawIDARB];
	outPosition = model * vec4(inPosition, 1);
	outNormal   = inverse(transpose(model)) * vec4(inNormal, 0);
	outUVs      = inUVs;
	gl_Position = vp * outPosition;
}
