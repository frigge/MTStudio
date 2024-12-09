#version 460
#extension GL_EXT_ray_tracing : require

#include "modules/hitinfo.glsl"
layout(location = 0) rayPayloadInEXT HitInfo hitInfo;

void main()
{
	hitInfo.pos      = vec3(0);
	hitInfo.normal   = vec3(0);
	hitInfo.tangent  = vec3(0);
	hitInfo.uv       = vec2(0);
	hitInfo.depth    = gl_RayTmaxEXT;
	hitInfo.objectId = (1 << 16) - 1;
}
