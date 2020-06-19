#version 450
#extension GL_ARB_shader_draw_parameters : enable

//TODO define incomming vertex attributes: position and normal
//@EXERCISE
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
// <==
layout(location = 2) in vec2 inUVs;

//TODO define outgoing vertex attributes
//@EXERCISE
layout(location = 0) out vec4 outPosition;
layout(location = 1) out vec4 outNormal;
// <==

layout (binding = 0) uniform UniformBufferObject {
	mat4 view;
	mat4 proj;
} vp;

layout (binding = 1) buffer Transformation {
	mat4 trans[];
};

void main()
{
	mat4 viewproj = vp.proj * vp.view;

	mat4 model = trans[gl_DrawIDARB];
	//TODO define position and normal values as output to the fragment
	//shader in world coordinates
	//@EXERCISE
	outPosition   = model * vec4(inPosition, 1);
	outNormal     = vec4(inNormal, 0);
	// <==
	gl_Position   = viewproj * outPosition;
}
