#version 460
#extension GL_EXT_ray_tracing : require

layout(location = 0) rayPayloadInEXT vec4 hit_value;

void main()
{
	hit_value = vec4(1);
}
