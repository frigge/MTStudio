#version 460
#extension GL_NV_ray_tracing : require

struct HitValue {
	vec3 normal;
	vec3 tangent;
	vec3 bitangent;
	vec2 uv;
	float depth;
	int id;
};

layout(location = 0) rayPayloadInNV HitValue hitValue;

void main()
{
	hitValue.depth     = gl_RayTmaxNV;
	hitValue.normal    = vec3(0);
	hitValue.tangent   = vec3(0);
	hitValue.bitangent = vec3(0);
	hitValue.uv        = vec2(0);
	hitValue.id        = 0;
}
