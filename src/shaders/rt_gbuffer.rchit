#version 460
#extension GL_NV_ray_tracing : require

struct HitValue {
	vec3 position;
	vec3 normal;
};

hitAttributeNV vec2 uv;

layout(location = 0) rayPayloadInNV HitValue hitValue;

layout (binding = 4) buffer Position { float position[]; };
layout (binding = 5) buffer Normal   { float normal[]; };
layout (binding = 6) buffer Index    { uint  indices[]; };

void main()
{
	ivec3 index = ivec3(indices[3 * gl_PrimitiveID],
	                    indices[3 * gl_PrimitiveID + 1],
	                    indices[3 * gl_PrimitiveID + 2]);

	vec3 p0 = vec3(position[index.x * 3],
	               position[index.x * 3 + 1],
	               position[index.x * 3 + 2]);
	vec3 p1 = vec3(position[index.y * 3],
	               position[index.y * 3 + 1],
	               position[index.y * 3 + 2]);
	vec3 p2 = vec3(position[index.z * 3],
	               position[index.z * 3 + 1],
	               position[index.z * 3 + 2]);

	vec3 n0 = vec3(
	    normal[index.x * 3], normal[index.x * 3 + 1], normal[index.x * 3 + 2]);
	vec3 n1 = vec3(
	    normal[index.y * 3], normal[index.y * 3 + 1], normal[index.y * 3 + 2]);
	vec3 n2 = vec3(
	    normal[index.z * 3], normal[index.z * 3 + 1], normal[index.z * 3 + 2]);

	hitValue.normal =
	    normalize(n1 * uv.x + n2 * uv.y + n0 * (1.f - uv.x - uv.y));

	hitValue.position = ((p1 * uv.x + p2 * uv.y + p0 * (1.f - uv.x - uv.y)) + vec3(1)) * 0.5f;
}
