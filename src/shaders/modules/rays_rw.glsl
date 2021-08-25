#ifndef RAYS_BINDING_SET
#define RAYS_BINDING_SET 0
#endif
#ifndef RAYS_ORIGIN_BINDING
#define RAYS_ORIGIN_BINDING rays_origin
#endif
#ifndef RAYS_DIRECTION_BINDING
#define RAYS_DIRECTION_BINDING rays_direction
#endif
layout(set = RAYS_BINDING_SET, binding = 0, rgba32f) uniform image2D RAYS_ORIGIN_BINDING;
layout(set = RAYS_BINDING_SET, binding = 1, rgba32f) uniform image2D RAYS_DIRECTION_BINDING;

#ifndef RAYS_GET_RAY
#define RAYS_GET_RAY get_ray
#endif
Ray RAYS_GET_RAY(ivec2 coord)
{
	Ray  ray;
	vec4 tmp = imageLoad(RAYS_ORIGIN_BINDING, coord);
	ray.o    = tmp.xyz;
	ray.tmin = tmp.w;
	tmp      = imageLoad(RAYS_DIRECTION_BINDING, coord);
	ray.dir  = tmp.xyz;
	ray.tmax = tmp.w;
	return ray;
}

#ifndef RAYS_SET_RAY
#define RAYS_SET_RAY set_ray
#endif
void RAYS_SET_RAY(ivec2 coord, Ray ray)
{
	vec4 tmp;
	tmp.xyz = ray.o;
	tmp.w   = ray.tmin;
	imageStore(RAYS_ORIGIN_BINDING, coord, tmp);
	tmp.xyz = ray.dir;
	tmp.w   = ray.tmax;
	imageStore(RAYS_DIRECTION_BINDING, coord, tmp);
}

#undef RAYS_BINDING_SET
#undef RAYS_ORIGIN_BINDING
#undef RAYS_DIRECTION_BINDING
#undef RAYS_GET_RAY
#undef RAYS_SET_RAY
