#ifndef RAYS_BINDING_SET
#define RAYS_BINDING_SET 0
#endif

#define RAYS_ORIGIN_BINDING    layout(set = RAYS_BINDING_SET, binding = 0, rgba32f) uniform image2D
#define RAYS_DIRECTION_BINDING layout(set = RAYS_BINDING_SET, binding = 1, rgba32f) uniform image2D

#ifndef RAYS_CUSTOM_NAMES
 RAYS_ORIGIN_BINDING    rays_origin;
 RAYS_DIRECTION_BINDING rays_direction;
#undef RAYS_CUSTOM_NAMES
#endif

#undef RAYS_BINDING_SET
