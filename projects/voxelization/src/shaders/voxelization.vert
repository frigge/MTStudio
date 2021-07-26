#version 450
#extension GL_ARB_shader_draw_parameters : enable

layout(location = 0) in vec3 inPosition;
layout(location = 0) out vec3 color;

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

layout (binding = 2) uniform sampler2D depthTx;

void main()
{

	vec2 grid_size = vec2(10);

	ivec2 size = textureSize(depthTx, 0).xy;
	vec2 pixel_size = grid_size / vec2(size);

	int voxels = int(pow(4.f, float(settings.n_voxels)));
	int width = int(sqrt(voxels));
	int n_mip_levels = findMSB(size.x);
	int mip_level = n_mip_levels - findMSB(width);

	// ivec2 cell_idx = ivec2(gl_InstanceIndex % width, gl_InstanceIndex / width);
	ivec2 cell_idx = ivec2(n_mip_levels, 0);

	float depth = texelFetch(depthTx, cell_idx, mip_level).r;
	vec3 bbox_size = (settings.bbmax - settings.bbmin).xyz;
	vec2 cell_size = vec2(width / bbox_size.x, width / bbox_size.y);
	vec3  cell_pos = settings.bbmin.xyz + inPosition * vec3(cell_size, 1) +
	                vec3(cell_idx, 0) / float(1) *
	                    vec3(bbox_size.xy, 0);

	gl_Position = vp.proj * vp.view * vec4(cell_pos, 1);

	color = vec3(1, 0, 0);
}
