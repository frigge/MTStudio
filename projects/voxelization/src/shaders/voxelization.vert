#version 450
#extension GL_ARB_shader_draw_parameters : enable

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec3 inTangent;
layout(location = 3) in vec2 inUVs;

layout(location = 0) out vec4 outPosition;

//voxel cam
layout (binding = 0) uniform UniformBufferObject {
	mat4 view;
	mat4 proj;
} vp;

layout (binding = 1) buffer Transformation {
	mat4 trans[];
};

layout(constant_id = 0) const int use_pushconstant = 0;
layout(push_constant) uniform DrawID { int drawID; };

void main()
{
	int id = drawID;
	if (use_pushconstant == 0) {
		id = gl_DrawIDARB;
	}

	mat4 viewproj = vp.proj * vp.view;
	mat4 model = trans[id];

	outPosition   = model * vec4(inPosition, 1);
	gl_Position   = viewproj * outPosition;
}
