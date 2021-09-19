#ifndef HITINFO_H
#define HITINFO_H

struct HitInfo
{
	vec3  pos;
	vec3  normal;
	vec3  tangent;
	vec2  uv;
	float depth;
	uint  objectId;
};

#endif // GBUFFER_H
