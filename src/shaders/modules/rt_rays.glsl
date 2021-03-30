#ifndef RT_RAYS
#define RT_RAYS

#ifndef RT_RAYS_BINDING_SET
#define RT_RAYS_BINDING_SET 0
#endif

layout(set = RT_RAYS_BINDING_SET, binding = 0, rgba32f) uniform image2D ray_origin;
layout(set = RT_RAYS_BINDING_SET, binding = 1, rgba32f) uniform image2D ray_direction;

#endif
