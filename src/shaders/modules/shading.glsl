struct Light
{
	vec4   dir;
	vec3   color;
};

struct DoubleLight
{
	vec3   dir;
	double d;
	vec3   color;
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

struct DoublePointLight
{
	dvec3 pos;
	vec3 color;
};

DoubleLight standard_double_light(DoublePointLight p, dvec3 hitp)
{
	DoubleLight l =
	    DoubleLight(vec3(p.pos - vec3(hitp)), distance(dvec3(p.pos), hitp), p.color);
	l.dir.xyz /= float(l.d);

	return l;
}

Light standard_light(PointLight p, vec3 hitp)
{
	Light l = Light(vec4(vec3(p.pos - hitp), 1), p.color);
	l.dir.w = length(l.dir.xyz);
	l.dir.xyz /= l.dir.w;

	return l;
}

float lambert(Light l, vec3 n)
{
	return max(0, dot(-l.dir.xyz, n)) / (l.dir.w * l.dir.w);
}
