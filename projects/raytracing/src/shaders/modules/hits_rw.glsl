#ifndef HITS_RW_H
#define HITS_RW_H

#ifndef RT_HITS_BINDING_SET
#define RT_HITS_BINDING_SET 0
#endif

#define RT_HITS_POSITION_BINDING layout(set = RT_HITS_BINDING_SET, binding = 0, rgba32f) uniform image2D
#define RT_HITS_NORMAL_BINDING   layout(set = RT_HITS_BINDING_SET, binding = 1, rgba32f) uniform image2D
#define RT_HITS_TANGENT_BINDING  layout(set = RT_HITS_BINDING_SET, binding = 2, rgba32f) uniform image2D
#define RT_HITS_UV_BINDING       layout(set = RT_HITS_BINDING_SET, binding = 3, rg32f)   uniform image2D
#define RT_HITS_DEPTH_BINDING    layout(set = RT_HITS_BINDING_SET, binding = 4, r32f)    uniform image2D
#define RT_HITS_OBJECTID_BINDING layout(set = RT_HITS_BINDING_SET, binding = 5, r16ui)   uniform uimage2D

#ifndef RT_HITS_CUSTOM_NAMES
RT_HITS_POSITION_BINDING positionImg;
RT_HITS_NORMAL_BINDING   normalImg;
RT_HITS_TANGENT_BINDING  tangentImg;
RT_HITS_UV_BINDING       uvImg;
RT_HITS_DEPTH_BINDING    depthImg;
RT_HITS_OBJECTID_BINDING objectIdImg;

#include "modules/hitinfo.glsl"
HitInfo get_hitinfo(ivec2 coord)
{
	HitInfo ret;
	ret.pos      = imageLoad(positionImg, coord).xyz;
	ret.normal   = imageLoad(normalImg, coord).xyz;
	ret.tangent  = imageLoad(tangentImg, coord).xyz;
    ret.eye      = vec3(0);
	ret.uv       = imageLoad(uvImg, coord).xy;
	ret.depth    = imageLoad(depthImg, coord).r;
	ret.objectId = imageLoad(objectIdImg, coord).r - 1;
	return ret;
}

void set_hitinfo(ivec2 coord, HitInfo info)
{
	imageStore(positionImg, coord, vec4(info.pos, 1));
	imageStore(normalImg, coord, vec4(info.normal, 1));
	imageStore(tangentImg, coord, vec4(info.tangent, 1));
	imageStore(uvImg, coord, vec4(info.uv, 0, 1));
	imageStore(depthImg, coord, vec4(info.depth));
	imageStore(objectIdImg, coord, uvec4(info.objectId + 1));
}
#endif

#undef RT_HITS_CUSTOM_NAMES
#undef RT_HITS_BINDING_SET

#endif // HITS_RW_H
