#version 450
#extension GL_ARB_shader_draw_parameters : enable

layout(location = 0) in vec3 inPosition;

//voxel cam
layout (binding = 0) uniform UniformBufferObject {
	mat4 view;
	mat4 proj;
} vp;

layout (binding = 1) uniform sampler2D positions;

layout (binding = 2) uniform Settings {
	int n_voxels;
} settings;

void main()
{

	vec2 grid_size = vec2(10);

	ivec2 size = textureSize(positions, 0).xy;
	vec2 pixel_size = grid_size / vec2(size);

	ivec2 coord = ivec2(gl_InstanceIndex % size.x, gl_InstanceIndex / size.x);
	// vec3 pos = texelFetch(positions, coord, 0).xyz;
	vec3 pos = inPosition;

	vec2 xy = grid_size * vec2(coord) / vec2(size);
	pos.xy  = vec2(coord) + inPosition.xy * pixel_size;

	// gl_Position = vp.proj * vp.view * vec4(coord.x, coord.y, pos.z, 1);

	gl_Position = vp.proj * vp.view * vec4(inPosition + vec3(gl_InstanceIndex, 0, 0), 1);
}
