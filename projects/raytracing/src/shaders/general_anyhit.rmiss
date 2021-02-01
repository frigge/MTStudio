#version 460
#extension GL_NV_ray_tracing : require

struct HitValue {
	float miss;
};

layout(location = 0) rayPayloadInNV HitValue hitValue;

void main()
{
	hitValue.miss = 1;
}
