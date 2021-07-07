#ifndef GBUFFER_BINDING_SET
#define GBUFFER_BINDING_SET 0
#endif

#define GBUFFER_POSITION_BINDING layout(set = GBUFFER_BINDING_SET, binding = 0)        uniform sampler2D
#define GBUFFER_NORMAL_BINDING   layout(set = GBUFFER_BINDING_SET, binding = 1)        uniform sampler2D
#define GBUFFER_TANGENT_BINDING  layout(set = GBUFFER_BINDING_SET, binding = 2)        uniform sampler2D
#define GBUFFER_UV_BINDING       layout(set = GBUFFER_BINDING_SET, binding = 3)        uniform sampler2D
#define GBUFFER_DEPTH_BINDING    layout(set = GBUFFER_BINDING_SET, binding = 4)        uniform sampler2D
#define GBUFFER_OBJECTID_BINDING layout(set = GBUFFER_BINDING_SET, binding = 5, r16ui) uniform uimage2D

#ifndef GBUFFER_CUSTOM_NAMES
 GBUFFER_POSITION_BINDING positionTx;
 GBUFFER_NORMAL_BINDING   normalTx;
 GBUFFER_TANGENT_BINDING  tangentTx;
 GBUFFER_UV_BINDING       uvTx;
 GBUFFER_DEPTH_BINDING    depthTx;
 GBUFFER_OBJECTID_BINDING objectIdx;
#else
#undef GBUFFER_CUSTOM_NAMES
#endif

#undef GBUFFER_BINDING_SET

#include "hitinfo.glsl"

#ifndef GBUFFER_H
#define GBUFFER_H

HitInfo get_hitinfo(vec2 uv, uvec2 coord)
{
	HitInfo ret;
	ret.pos      = texture(positionTx, uv).xyz;
	ret.normal   = texture(normalTx, uv).xyz;
	ret.tangent  = texture(tangentTx, uv).xyz;
	ret.uv       = texture(uvTx, uv).xy;
	ret.depth    = texture(depthTx, uv).r;
	ret.objectId = imageLoad(objectIdx, coord).r - 1;
	return ret;
}

#endif // GBUFFER_H
