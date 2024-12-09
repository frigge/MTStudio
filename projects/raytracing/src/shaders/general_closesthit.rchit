#version 460
#extension GL_EXT_ray_tracing : require

#define GEOMETRY_BINDING_SET 3
#include "modules/geometry.glsl"

hitAttributeEXT vec2 uv;

#include "modules/hitinfo.glsl"
layout(location = 0) rayPayloadInEXT HitInfo hitInfo;

void main()
{
	ivec3 index = ivec3(indices[3 * gl_PrimitiveID + gl_InstanceCustomIndexEXT],
	                    indices[3 * gl_PrimitiveID + gl_InstanceCustomIndexEXT + 1],
	                    indices[3 * gl_PrimitiveID + gl_InstanceCustomIndexEXT + 2]);

	Triangle tri = get_triangle(index);

	mat4 normalMat = inverse(transpose(mat4(gl_ObjectToWorldEXT)));
	hitInfo.pos = gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT * gl_HitTEXT;
	hitInfo.normal =
	    normalize((normalMat * vec4(tri.n1 * uv.x + tri.n2 * uv.y + tri.n0 * (1.f - uv.x - uv.y), 0)).xyz);
	hitInfo.tangent =
	    normalize((normalMat * vec4(tri.t1 * uv.x + tri.t2 * uv.y + tri.t0 * (1.f - uv.x - uv.y), 0)).xyz);
	hitInfo.uv =
	    tri.st1 * uv.x + tri.st2 * uv.y + tri.st0 * (1.f - uv.x - uv.y);
    hitInfo.uv.y = 1.f - hitInfo.uv.y;
	hitInfo.depth = gl_HitTEXT;
	hitInfo.objectId = gl_InstanceID;
}
