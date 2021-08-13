#ifndef MATERIALS_H

#define MATERIALS_H

struct PBRMaterial
{
	vec4  albedo;
	float specular;
	float roughness;
	float metalness;
	float occlusion;
};

#endif // MATERIALS_H
