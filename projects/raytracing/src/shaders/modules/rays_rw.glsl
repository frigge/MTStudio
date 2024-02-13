#ifndef RAYS_RW_H
#define RAYS_RW_H

#ifndef RAYS_BINDING_SET
#define RAYS_BINDING_SET 0
#endif

layout(set = RAYS_BINDING_SET, binding = 0, rgba32f) uniform image2D ray_origins[];
layout(set = RAYS_BINDING_SET, binding = 1, rgba32f) uniform image2D ray_directions[];

Ray get_ray(ivec2 coord, int idx)
{
	Ray  ray;
	vec4 tmp = imageLoad(ray_origins[idx], coord);
	ray.o    = tmp.xyz;
	ray.tmin = tmp.w;
	tmp      = imageLoad(ray_directions[idx], coord);
	ray.dir  = tmp.xyz;
	ray.tmax = tmp.w;
	return ray;
}

void set_ray(ivec2 coord, Ray ray, int idx)
{
	vec4 tmp;
	tmp.xyz = ray.o;
	tmp.w   = ray.tmin;
	imageStore(ray_origins[idx], coord, tmp);
	tmp.xyz = ray.dir;
	tmp.w   = ray.tmax;
	imageStore(ray_directions[idx], coord, tmp);
}

#endif // RAYS_RW_H
