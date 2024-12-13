#version 460
#extension GL_EXT_ray_tracing : require

#include "modules/hitinfo.glsl"
layout(location = 0) rayPayloadInEXT HitInfo hitInfo;

void main()
{
    hitInfo = default_hitinfo();
}
