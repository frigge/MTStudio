#ifndef GBUFFER
#define GBUFFER

#ifndef GBUFFER_BINDING_SET
#define GBUFFER_BINDING_SET 0
#endif

layout(set = GBUFFER_BINDING_SET, binding = 0) uniform sampler2D positionTx;
layout(set = GBUFFER_BINDING_SET, binding = 1) uniform sampler2D normalTx;
layout(set = GBUFFER_BINDING_SET, binding = 2) uniform sampler2D tangentTx;
layout(set = GBUFFER_BINDING_SET, binding = 3) uniform sampler2D uvTx;
layout(set = GBUFFER_BINDING_SET, binding = 4) uniform sampler2D depthTx;
layout(set = GBUFFER_BINDING_SET, binding = 5, r16ui) uniform uimage2D  objectIdx;

#endif
