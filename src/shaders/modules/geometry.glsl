#ifndef GEOMETRY
#define GEOMETRY

#ifndef GEOMETRY_BINDING_SET
#define GEOMETRY_BINDING_SET 0
#endif

layout(set = GEOMETRY_BINDING_SET, binding = 0) buffer Normal { float normal[]; };
layout(set = GEOMETRY_BINDING_SET, binding = 1) buffer Tangent { float tangent[]; };
layout(set = GEOMETRY_BINDING_SET, binding = 2) buffer Coordinates { vec2 coords[]; };
layout(set = GEOMETRY_BINDING_SET, binding = 3) buffer Index { uint indices[]; };

struct Triangle {
	vec3 n0;
	vec3 n1;
	vec3 n2;

	vec3 t0;
	vec3 t1;
	vec3 t2;

	vec3 b0;
	vec3 b1;
	vec3 b2;

	vec2 st0;
	vec2 st1;
	vec2 st2;
};

Triangle get_triangle(ivec3 index)
{
	Triangle ret;
	ret.st0 = coords[index.x];
	ret.st1 = coords[index.y];
	ret.st2 = coords[index.z];

	ret.n0 = vec3(
	    normal[index.x * 3], normal[index.x * 3 + 1], normal[index.x * 3 + 2]);
	ret.n1 = vec3(
	    normal[index.y * 3], normal[index.y * 3 + 1], normal[index.y * 3 + 2]);
	ret.n2 = vec3(
	    normal[index.z * 3], normal[index.z * 3 + 1], normal[index.z * 3 + 2]);

	ret.t0 = vec3(
	    tangent[index.x * 3], tangent[index.x * 3 + 1], tangent[index.x * 3 + 2]);
	ret.t1 = vec3(
	    tangent[index.y * 3], tangent[index.y * 3 + 1], tangent[index.y * 3 + 2]);
	ret.t2 = vec3(
	    tangent[index.z * 3], tangent[index.z * 3 + 1], tangent[index.z * 3 + 2]);

	return ret;
}

#endif
