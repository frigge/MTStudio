struct Triangle {
	vec3 p0;
	vec3 p1;
	vec3 p2;

	vec3 n0;
	vec3 n1;
	vec3 n2;
};

Triangle get_triangle(ivec3 index)
{
	Triangle ret;
	ret.p0 = vec3(position[index.x * 3],
	              position[index.x * 3 + 1],
	              position[index.x * 3 + 2]);
	ret.p1 = vec3(position[index.y * 3],
	              position[index.y * 3 + 1],
	              position[index.y * 3 + 2]);
	ret.p2 = vec3(position[index.z * 3],
	              position[index.z * 3 + 1],
	              position[index.z * 3 + 2]);

	ret.n0 = vec3(
	    normal[index.x * 3], normal[index.x * 3 + 1], normal[index.x * 3 + 2]);
	ret.n1 = vec3(
	    normal[index.y * 3], normal[index.y * 3 + 1], normal[index.y * 3 + 2]);
	ret.n2 = vec3(
	    normal[index.z * 3], normal[index.z * 3 + 1], normal[index.z * 3 + 2]);

	return ret;
}
