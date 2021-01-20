#version 460
#extension GL_NV_ray_tracing : require

struct HitValue {
	float missed;
};

layout(location = 0) rayPayloadInNV HitValue hitValue;

void main()
{
	hitValue.missed = 1.0;
}
