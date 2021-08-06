#ifndef RT_HITS_BINDING_SET
#define RT_HITS_BINDING_SET 0
#endif

#define RT_HITS_POSITION_BINDING layout(set = RT_HITS_BINDING_SET, binding = 0, rgba32f) uniform image2D
#define RT_HITS_NORMAL_BINDING   layout(set = RT_HITS_BINDING_SET, binding = 1, rgba32f) uniform image2D
#define RT_HITS_TANGENT_BINDING  layout(set = RT_HITS_BINDING_SET, binding = 2, rgba32f) uniform image2D
#define RT_HITS_UV_BINDING       layout(set = RT_HITS_BINDING_SET, binding = 3, rg16f)   uniform image2D
#define RT_HITS_DEPTH_BINDING    layout(set = RT_HITS_BINDING_SET, binding = 4, r32f)    uniform image2D
#define RT_HITS_OBJECTID_BINDING layout(set = RT_HITS_BINDING_SET, binding = 5, r16ui)   uniform uimage2D

#ifndef RT_HITS_CUSTOM_NAMES
RT_HITS_POSITION_BINDING positionTx;
RT_HITS_NORMAL_BINDING   normalTx;
RT_HITS_TANGENT_BINDING  tangentTx;
RT_HITS_UV_BINDING       uvTx;
RT_HITS_DEPTH_BINDING    depthTx;
RT_HITS_OBJECTID_BINDING objectIdTx;

#include "hitinfo.glsl"
HitInfo get_hitinfo(ivec2 coord)
{
	HitInfo ret;
	ret.pos      = imageLoad(positionTx, coord).xyz;
	ret.normal   = imageLoad(normalTx, coord).xyz;
	ret.tangent  = imageLoad(tangentTx, coord).xyz;
	ret.uv       = imageLoad(uvTx, coord).xy;
	ret.depth    = imageLoad(depthTx, coord).r;
	ret.objectId = imageLoad(objectIdTx, coord).r - 1;
	return ret;
}

void set_hitinfo(ivec2 coord, HitInfo info)
{
	imageStore(positionTx, coord, vec4(info.pos, 1));
	imageStore(normalTx, coord, vec4(info.normal, 0));
	imageStore(tangentTx, coord, vec4(info.tangent, 0));
	imageStore(uvTx, coord, vec4(info.uv, 0, 0));
	imageStore(depthTx, coord, vec4(info.depth));
	imageStore(objectIdTx, coord, uvec4(info.objectId + 1));
}
#endif

#undef RT_HITS_CUSTOM_NAMES
#undef RT_HITS_BINDING_SET
