#version 450

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec3 inTangent;
layout(location = 3) in vec2 inUVs;

layout(location = 0) out vec4 outPosition;

layout (binding = 0) uniform UniformBufferObject {
	mat4 view;
	mat4 proj;
} vp;

layout (binding = 1) buffer Transformation {
	mat4 trans[];
};

layout(push_constant) uniform DrawID { int drawID; };

void main()
{
	mat4 viewproj = vp.proj * vp.view;

	mat4 model = trans[drawID];
	outPosition   = model * vec4(inPosition, 1);
	gl_Position   = viewproj * outPosition;
}
