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
GBUFFER_OBJECTID_BINDING objectIdTx;

#ifndef GBUFFER_H
#define GBUFFER_H
#include "hitinfo.glsl"
HitInfo get_gbuffer(ivec2 coord)
{
	HitInfo ret;
	ret.pos      = texelFetch(positionTx, coord, 0).xyz;
	ret.normal   = texelFetch(normalTx, coord, 0).xyz;
	ret.tangent  = texelFetch(tangentTx, coord, 0).xyz;
	ret.uv       = texelFetch(uvTx, coord, 0).xy;
	ret.depth    = texelFetch(depthTx, coord, 0).r;
	ret.objectId = imageLoad(objectIdTx, coord).r - 1;
	return ret;
}
#undef GBUFFER_BINDING_SET
#endif // GBUFFER_H
#endif

#undef GBUFFER_CUSTOM_NAMES
