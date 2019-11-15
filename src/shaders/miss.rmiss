#version 460
#extension GL_NV_ray_tracing : require

layout(location = 0) rayPayloadInNV vec4 hit_value;

void main()
{
	hit_value = vec4(1);
}
