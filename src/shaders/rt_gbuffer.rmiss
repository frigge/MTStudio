#version 460
#extension GL_NV_ray_tracing : require

struct HitValue {
	vec3 position;
	vec3 normal;
};

layout(location = 0) rayPayloadInNV HitValue hitValue;

void main()
{
	hitValue.position = vec3(0);
	hitValue.normal = vec3(0);
}
