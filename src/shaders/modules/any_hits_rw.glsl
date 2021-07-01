#ifndef ANY_HITS
#define ANY_HITS

#ifndef ANY_HITS_BINDING_SET
#define ANY_HITS_BINDING_SET 0
#endif

layout(set = ANY_HITS_BINDING_SET, binding = 0, r32f) uniform image2D anyHitTx;

#endif
