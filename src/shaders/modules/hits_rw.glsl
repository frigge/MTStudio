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
RT_HITS_POSITION_BINDING hitPositionTx;
RT_HITS_NORMAL_BINDING   hitNormalTx;
RT_HITS_TANGENT_BINDING  hitTangentTx;
RT_HITS_UV_BINDING       hitUvTx;
RT_HITS_DEPTH_BINDING    hitDepthTx;
RT_HITS_OBJECTID_BINDING hitObjectIdxTx;
#endif

struct HitInfo
{
	vec3  pos;
	vec3  normal;
	vec3  tangent;
	vec2  uv;
	float depth;
	uint  objectId;
};

#undef RT_HITS_CUSTOM_NAMES
#undef RT_HITS_BINDING_SET
