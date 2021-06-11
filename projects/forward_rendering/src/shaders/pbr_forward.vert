#version 460

layout (location = 0) in vec3 inPosition;
layout (location = 1) in vec3 inNormal;
layout (location = 2) in vec3 inTangent;
layout (location = 3) in vec2 inUV;

layout (location = 0) out vec3 outPosition;
layout (location = 1) out vec3 outNormal;
layout (location = 2) out vec3 outTangent;
layout (location = 3) out vec2 outUV;
layout (location = 4) out int  outDrawID;

layout (binding = 0) uniform UniformBufferObject {
	mat4 view;
	mat4 proj;
} vp;

layout (binding = 2) buffer Transformation {
	mat4 trans[];
};

#ifdef USE_METAL
layout(push_constant) uniform DrawID { int drawID; };
#else
#define drawID gl_DrawID;
#endif

void main()
{
	outDrawID = drawID;

	mat4 model = trans[drawID];
	mat4 normalMat = transpose(inverse(model));
	outPosition   = (model * vec4(inPosition, 1)).xyz;
	outNormal     = (normalMat * vec4(inNormal, 0)).xyz;
	outTangent    = (normalMat * vec4(inTangent, 0)).xyz;
	outUV         = inUV;
	gl_Position   = vp.proj * vp.view * vec4(outPosition, 1);
}
