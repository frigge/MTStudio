#ifndef RAYS_BINDING_SET
#define RAYS_BINDING_SET 0
#endif
#ifndef RAYS_ORIGIN_BINDING
#define RAYS_ORIGIN_BINDING ray_origin
#endif
#ifndef RAYS_DIRECTION_BINDING
#define RAYS_DIRECTION_BINDING ray_direction
#endif
layout(set = RAYS_BINDING_SET, binding = 0) uniform sampler2D RAYS_ORIGIN_BINDING;
layout(set = RAYS_BINDING_SET, binding = 1) uniform sampler2D RAYS_DIRECTION_BINDING;

#ifndef RAYS_GET_RAY
#define RAYS_GET_RAY get_ray
#endif
Ray RAYS_GET_RAY(ivec2 coord)
{
	Ray  ray;
	vec4 tmp = texelFetch(RAYS_ORIGIN_BINDING, coord, 0);
	ray.o    = tmp.xyz;
	ray.tmin = tmp.w;
	tmp      = texelFetch(RAYS_DIRECTION_BINDING, coord, 0);
	ray.dir  = tmp.xyz;
	ray.tmax = tmp.w;
	return ray;
}

#undef RAYS_BINDING_SET
#undef RAYS_ORIGIN_BINDING
#undef RAYS_DIRECTION_BINDING
#undef RAYS_GET_RAY
#undef RAYS_SET_RAY
