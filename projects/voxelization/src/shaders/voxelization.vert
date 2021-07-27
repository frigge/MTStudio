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

#define VERTEX
#include "modules/random.glsl"

void main()
{

	vec2 grid_size = vec2(10);

	ivec2 size = textureSize(depthTx, 0).xy;
	vec2 pixel_size = grid_size / vec2(size);

	int   voxels       = int(pow(4.f, float(settings.n_voxels)));
	ivec2 voxel_cnt    = ivec2(sqrt(voxels));
	int   voxel_width  = size.x / voxel_cnt.x;
	int   n_mip_levels = findMSB(size.x);
	int   mip_level    = n_mip_levels - findMSB(voxel_width);

	ivec2 cell_idx =
	    ivec2(gl_InstanceIndex % voxel_cnt.x, gl_InstanceIndex / voxel_cnt.x);

	float depth     = texelFetch(depthTx, cell_idx, mip_level).r;
	vec3  bbox_size = (settings.bbmax - settings.bbmin).xyz;
	vec2 cell_size = vec2(bbox_size.x / voxel_width, bbox_size.y / voxel_width);
	vec3 pos       = (inPosition + vec3(1, 1, 0)) * 0.5f;
	vec3  cell_pos =
	    settings.bbmin.xyz + pos * vec3(cell_size * cell_idx * bbox_size.xy, 1);

	gl_Position = vp.proj * vp.view * vec4(cell_pos, 1);

	color = randColor(uvec2(cell_idx));
}
