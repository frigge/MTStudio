#version 460
#extension GL_NV_ray_tracing : require

layout (binding = 5) buffer Position { float position[]; };
layout (binding = 6) buffer Normal   { float normal[]; };
layout (binding = 7) buffer Index    { uint  indices[]; };

#include "modules/geometry.glsl"

struct HitValue {
	vec3 position;
	vec3 normal;
};

hitAttributeNV vec2 uv;

layout(location = 0) rayPayloadInNV HitValue hitValue;

void main()
{
	ivec3 index = ivec3(indices[3 * gl_PrimitiveID],
	                    indices[3 * gl_PrimitiveID + 1],
	                    indices[3 * gl_PrimitiveID + 2]);

	Triangle tri = get_triangle(index);

	hitValue.normal =
	    normalize(tri.n1 * uv.x + tri.n2 * uv.y + tri.n0 * (1.f - uv.x - uv.y));

	hitValue.position =
	    tri.p1 * uv.x + tri.p2 * uv.y + tri.p0 * (1.f - uv.x - uv.y);
}
