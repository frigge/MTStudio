#version 460
#extension GL_NV_ray_tracing : require

layout(binding = 4) buffer Coordinates { vec2 coords[]; };
layout(binding = 5) buffer Normal { float normal[]; };
layout(binding = 6) buffer Index { uint indices[]; };

#include "modules/geometry.glsl"

struct HitValue {
	float depth;
	vec3 normal;
	vec2 uv;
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

	hitValue.depth = gl_HitTNV;
	hitValue.uv =
	    tri.st1 * uv.x + tri.st2 * uv.y + tri.st0 * (1.f - uv.x - uv.y);
}
