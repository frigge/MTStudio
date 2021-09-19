#version 450
#extension GL_ARB_shader_draw_parameters : enable

layout(location = 0) in vec3 inPosition;
layout(location = 0) out vec3 color;
layout(location = 1) out float  voxel_thickness;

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

layout (binding = 2) uniform sampler2D depthFrontTx;
layout (binding = 3) uniform sampler2D depthBackTx;

#define VERTEX
#include "modules/random.glsl"

int fastLog2(int x)
{
	return findMSB(x);
}

void main()
{

	vec2 grid_size = vec2(10);

	ivec2 size = textureSize(depthFrontTx, 0).xy;

	int   voxels       = int(pow(4.f, float(settings.n_voxels)));
	ivec2 voxel_cnt    = ivec2(sqrt(voxels));
	int   n_mip_levels = int(log2(size.x));
	int   mip_level    = n_mip_levels - settings.n_voxels;

	ivec2 cell_idx =
	    ivec2(gl_InstanceIndex % voxel_cnt.x, gl_InstanceIndex / voxel_cnt.x);

	ivec2 mipSize = textureSize(depthFrontTx, mip_level);
	ivec2 coord = ivec2(cell_idx.x, mipSize.y - cell_idx.y - 1);
	vec3  bbox_size  = (settings.bbmax - settings.bbmin).xyz;
	float depth      = (1.f - texelFetch(depthFrontTx, coord, mip_level).r) * bbox_size.z;
	float depth_back = (1.f - texelFetch(depthBackTx, coord, mip_level).r) * bbox_size.z;
	voxel_thickness = depth_back - depth;
	vec2 cell_size = bbox_size.xy / vec2(voxel_cnt);
	vec3 pos       = (inPosition + vec3(1)) * 0.5f;
	vec3 cell_pos = pos * vec3(cell_size, voxel_thickness);
	vec3 offset = vec3(cell_size * vec2(cell_idx), depth);

	gl_Position = vp.proj * vp.view * vec4(settings.bbmin.xyz + cell_pos + offset, 1);

	color = randColor(uvec2(cell_idx));
}
