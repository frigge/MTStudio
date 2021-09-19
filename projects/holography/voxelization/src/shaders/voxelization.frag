#version 450
#extension GL_ARB_separate_shader_objects : enable

layout (location = 0) in vec3 color;

layout(location = 1) in float voxel_thickness;

layout (location = 0) out vec4 outdiffuse;

layout (binding = 1) uniform Settings {
	vec4 bbmin;
	vec4 bbmax;
	int n_voxels;
} settings;


void main()
{
	if (abs(voxel_thickness - (settings.bbmax - settings.bbmin).z) < 0.00001)
		discard;
	outdiffuse = vec4(color, 1);
}
