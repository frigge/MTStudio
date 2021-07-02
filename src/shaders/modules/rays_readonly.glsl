#ifndef RAYS_BINDING_SET
#define RAYS_BINDING_SET 0
#endif

#define RAYS_ORIGIN_BINDING    layout(set = RAYS_BINDING_SET, binding = 0) uniform sampler2D
#define RAYS_DIRECTION_BINDING layout(set = RAYS_BINDING_SET, binding = 1) uniform sampler2D

#ifndef RAYS_CUSTOM_NAMES
RAYS_ORIGIN_BINDING    ray_origin;
RAYS_DIRECTION_BINDING ray_direction;
#endif

#undef RAYS_CUSTOM_NAMES
#undef RAYS_BINDING_SET
