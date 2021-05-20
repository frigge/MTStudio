#version 450
#extension GL_ARB_shader_draw_parameters : enable

layout(location = 0) in vec3 inPosition;

//voxel cam
layout (binding = 0) uniform UniformBufferObject {
	mat4 view;
	mat4 proj;
} vp;

layout (binding = 1) uniform sampler2D positions;

void main()
{
	ivec2 size = textureSize(positions, 0).xy;
	ivec2 coord = ivec2(gl_VertexIndex % size.x, gl_VertexIndex / size.x);
	vec3 pos = texelFetch(positions, coord, 0).xyz;
	gl_Position = vp.proj * vp.view * vec4(pos, 1);
}
