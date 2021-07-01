#ifndef RT_HITS
#define RT_HITS

#ifndef RT_HITS_BINDING_SET
#define RT_HITS_BINDING_SET 0
#endif

layout(set = RT_HITS_BINDING_SET, binding = 0, rgba32f) uniform image2D position_image;
layout(set = RT_HITS_BINDING_SET, binding = 1, rgba32f) uniform image2D normal_image;
layout(set = RT_HITS_BINDING_SET, binding = 2, rgba32f) uniform image2D tangent_image;
layout(set = RT_HITS_BINDING_SET, binding = 3, rg16f) uniform image2D uv_image;
layout(set = RT_HITS_BINDING_SET, binding = 4, r16ui) uniform uimage2D objectIdxTx;
layout(set = RT_HITS_BINDING_SET, binding = 5, r32f) uniform image2D depth_image;

#endif
