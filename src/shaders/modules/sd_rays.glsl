#ifndef SD_RAYS
#define SD_RAYS

#ifndef SD_RAYS_BINDING_SET
#define SD_RAYS_BINDING_SET 0
#endif

layout(set = SD_RAYS_BINDING_SET, binding = 0, rgba32f) uniform image2D shadow_origin;
layout(set = SD_RAYS_BINDING_SET, binding = 1, rgba32f) uniform image2D shadow_direction;
layout(set = SD_RAYS_BINDING_SET, binding = 2, r32f) uniform image2D tmax;

#endif
