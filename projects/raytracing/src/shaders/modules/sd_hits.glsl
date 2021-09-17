#ifndef SD_HITS
#define SD_HITS

#ifndef SD_HITS_BINDING_SET
#define SD_HITS_BINDING_SET 0
#endif

layout(set = SD_HITS_BINDING_SET, binding = 0, r8_snorm) uniform image2D miss_image;

#endif
