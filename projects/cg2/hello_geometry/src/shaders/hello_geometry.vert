#version 450
#extension GL_ARB_shader_draw_parameters : enable

layout(location = 0) in vec3 inPosition;

layout(location = 0) out vec4 outPosition;

void main() {
	outPosition = vec4(inPosition, 1);
	gl_Position = outPosition;
}
