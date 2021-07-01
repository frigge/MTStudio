#ifndef RAYS_H
#define RAYS_H

#ifndef RAYS_BINDING_SET
#define RAYS_BINDING_SET 0
#endif

layout(set = RAYS_BINDING_SET, binding = 0) uniform sampler2D ray_origin;
layout(set = RAYS_BINDING_SET, binding = 1) uniform sampler2D ray_direction;

#endif // RAYS_H
