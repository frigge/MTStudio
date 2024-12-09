#version 460
#extension GL_EXT_ray_tracing : require

struct HitValue {
	float miss;
};

layout(location = 0) rayPayloadInEXT HitValue hitValue;

void main()
{
	hitValue.miss = 1;
}
