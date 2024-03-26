#ifndef RAYS_READONLY_H
#define RAYS_READONLY_H

#ifndef RAYS_BINDING_SET
#define RAYS_BINDING_SET 0
#endif
layout(set = RAYS_BINDING_SET, binding = 0) uniform sampler2D ray_origins[2];
layout(set = RAYS_BINDING_SET, binding = 1) uniform sampler2D ray_directions[2];

Ray get_ray(ivec2 coord, int idx)
{
	Ray  ray;
	vec4 tmp = texelFetch(ray_origins[idx], coord, 0);
	ray.o    = tmp.xyz;
	ray.tmin = tmp.w;
	tmp      = texelFetch(ray_directions[idx], coord, 0);
	ray.dir  = tmp.xyz;
	ray.tmax = tmp.w;
	return ray;
}

#endif // RAYS_READONLY_H
