struct Light
{
	vec4 dir;
	vec3 color;
};

struct DirectionalLight
{
	vec3 dir;
	vec3 color;
};

struct PointLight
{
	vec3 pos;
	vec3 color;
};

Light standard_light(PointLight p, vec3 hitp)
{
	Light l = Light(vec4(vec3(hitp - p.pos), 1), p.color);
	l.dir.w = length(l.dir.xyz);
	l.dir.xyz /= l.dir.w;

	return l;
}

vec3 lambert(Light l, vec3 n)
{
	return vec3(dot(-l.dir.xyz, n) / (l.dir.w * l.dir.w)) * l.color;
}
