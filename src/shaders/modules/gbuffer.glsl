#ifndef GBUFFER_BINDING_SET
#define GBUFFER_BINDING_SET 0
#endif

#define GBUFFER_POSITION_BINDING(SET) layout(set = SET, binding = 0)        uniform sampler2D
#define GBUFFER_NORMAL_BINDING(SET)   layout(set = SET, binding = 1)        uniform sampler2D
#define GBUFFER_TANGENT_BINDING(SET)  layout(set = SET, binding = 2)        uniform sampler2D
#define GBUFFER_UV_BINDING(SET)       layout(set = SET, binding = 3)        uniform sampler2D
#define GBUFFER_DEPTH_BINDING(SET)    layout(set = SET, binding = 4)        uniform sampler2D
#define GBUFFER_OBJECTID_BINDING(SET) layout(set = SET, binding = 5, r16ui) uniform uimage2D

#ifndef GBUFFER_CUSTOM_NAMES
 GBUFFER_POSITION_BINDING(GBUFFER_BINDING_SET) positionTx;
 GBUFFER_NORMAL_BINDING(GBUFFER_BINDING_SET)   normalTx;
 GBUFFER_TANGENT_BINDING(GBUFFER_BINDING_SET)  tangentTx;
 GBUFFER_UV_BINDING(GBUFFER_BINDING_SET)       uvTx;
 GBUFFER_DEPTH_BINDING(GBUFFER_BINDING_SET)    depthTx;
 GBUFFER_OBJECTID_BINDING(GBUFFER_BINDING_SET) objectIdx;
#endif

#undef GBUFFER_BINDING_SET

#ifndef GBUFFER_H
#define GBUFFER_H

#ifndef GBUFFER_CUSTOM_NAMES

#include "hitinfo.glsl"
HitInfo get_hitinfo(ivec2 coord)
{
	HitInfo ret;
	ret.pos      = texelFetch(positionTx, coord, 0).xyz;
	ret.normal   = texelFetch(normalTx, coord, 0).xyz;
	ret.tangent  = texelFetch(tangentTx, coord, 0).xyz;
	ret.uv       = texelFetch(uvTx, coord, 0).xy;
	ret.depth    = texelFetch(depthTx, coord, 0).r;
	ret.objectId = imageLoad(objectIdx, coord).r - 1;
	return ret;
}
#endif

#ifdef GBUFFER_CUSTOM_NAMES
#undef GBUFFER_CUSTOM_NAMES
#endif

#endif // GBUFFER_H
