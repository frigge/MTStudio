#version 460
#extension GL_NV_ray_tracing : require

#define GEOMETRY_BINDING_SET 3
#include "modules/geometry.glsl"

struct HitValue {
	vec3  normal;
	vec3  tangent;
	vec3  bitangent;
	vec2  uv;
	float depth;
	int id;
};

hitAttributeNV vec2 uv;

layout(location = 0) rayPayloadInNV HitValue hitValue;

void main()
{
	ivec3 index = ivec3(indices[3 * gl_PrimitiveID + gl_InstanceCustomIndexNV],
	                    indices[3 * gl_PrimitiveID + gl_InstanceCustomIndexNV + 1],
	                    indices[3 * gl_PrimitiveID + gl_InstanceCustomIndexNV + 2]);

	Triangle tri = get_triangle(index);

	hitValue.normal =
	    normalize(tri.n1 * uv.x + tri.n2 * uv.y + tri.n0 * (1.f - uv.x - uv.y));
	hitValue.tangent =
	    normalize(tri.t1 * uv.x + tri.t2 * uv.y + tri.t0 * (1.f - uv.x - uv.y));
	hitValue.bitangent =
	    normalize(tri.b1 * uv.x + tri.b2 * uv.y + tri.b0 * (1.f - uv.x - uv.y));

	hitValue.uv =
	    tri.st1 * uv.x + tri.st2 * uv.y + tri.st0 * (1.f - uv.x - uv.y);
	hitValue.depth = gl_HitTNV;
	hitValue.id = gl_InstanceID + 1;
}
