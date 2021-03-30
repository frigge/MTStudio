#ifndef SD_HITS
#define SD_HITS

#ifndef SD_HITS_BINDING_SET
#define SD_HITS_BINDING_SET 0
#endif

layout(set = SD_HITS_BINDING_SET, binding = 0, r32f) uniform image2D miss_image;

#endif
