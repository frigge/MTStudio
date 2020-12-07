#version 460
#extension GL_NV_ray_tracing : require

struct HitValue {
	float depth;
	vec3 normal;
	vec2 uv;
};

layout(location = 0) rayPayloadInNV HitValue hitValue;

void main()
{
	hitValue.depth  = gl_RayTmaxNV;
	hitValue.normal = vec3(0);
	hitValue.uv     = vec2(0);
}
