#version 450
#extension GL_ARB_separate_shader_objects : enable

layout (location = 0) out vec4 output_color;

layout (location = 0) in vec3 inPosition;
layout (location = 1) in vec3 inNormal;

void main()
{
	// This operates the same way as in hello_projections, except that we're drawing
	// slightly transparent geometry instead of discarding. This looks a bit odd, but don't let that distract you.
	if(abs(inPosition.x) > 1 || abs(inPosition.y) > 1 || abs(inPosition.z - 0.5) > 0.5) {
		output_color = vec4(1, 1, 1, .2);
	}
	else {
		output_color = vec4((inNormal + vec3(1)) * 0.5f, 1);
	}
}
