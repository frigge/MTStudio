#version 460
#extension GL_NV_ray_tracing : require

#define GEOMETRY_BINDING_SET 3
#include "modules/geometry.glsl"

hitAttributeNV vec2 uv;

#include "modules/hitinfo.glsl"
layout(location = 0) rayPayloadInNV HitInfo hitInfo;

void main()
{
	ivec3 index = ivec3(indices[3 * gl_PrimitiveID + gl_InstanceCustomIndexNV],
	                    indices[3 * gl_PrimitiveID + gl_InstanceCustomIndexNV + 1],
	                    indices[3 * gl_PrimitiveID + gl_InstanceCustomIndexNV + 2]);

	Triangle tri = get_triangle(index);

	hitInfo.pos = gl_WorldRayOriginNV + gl_WorldRayDirectionNV * gl_HitTNV;
	hitInfo.normal =
	    normalize(tri.n1 * uv.x + tri.n2 * uv.y + tri.n0 * (1.f - uv.x - uv.y));
	hitInfo.tangent =
	    normalize(tri.t1 * uv.x + tri.t2 * uv.y + tri.t0 * (1.f - uv.x - uv.y));
	hitInfo.uv =
	    tri.st1 * uv.x + tri.st2 * uv.y + tri.st0 * (1.f - uv.x - uv.y);
	hitInfo.depth = gl_HitTNV;
	hitInfo.objectId = gl_InstanceID;
}
