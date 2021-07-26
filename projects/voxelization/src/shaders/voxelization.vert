#version 450
#extension GL_ARB_shader_draw_parameters : enable

layout(location = 0) in vec3 inPosition;

//voxel cam
layout (binding = 0) uniform UniformBufferObject {
	mat4 view;
	mat4 proj;
} vp;

layout (binding = 1) uniform Settings {
	vec4 bbmin;
	vec4 bbmax;
	int n_voxels;
} settings;

layout (binding = 2) uniform sampler2D positions;

void main()
{

	vec2 grid_size = vec2(10);

	ivec2 size = textureSize(positions, 0).xy;
	vec2 pixel_size = grid_size / vec2(size);

	int voxels = int(pow(4.f, float(settings.n_voxels)));
	int width = int(sqrt(voxels));
	ivec2 cell_idx = ivec2(gl_InstanceIndex % width, gl_InstanceIndex / width);
	gl_Position    = vp.proj * vp.view *
	              vec4(settings.bbmin.xyz + inPosition +
	                       vec3(cell_idx, 0) / float(width) *
	                           vec3((settings.bbmax - settings.bbmin).xy, 0) * 0.5,
	                   1);
}
