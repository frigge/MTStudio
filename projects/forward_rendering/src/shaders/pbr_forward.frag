#version 450
#extension GL_ARB_separate_shader_objects : enable

layout (location = 0) out vec4 outcolor;

layout (location = 0) in vec3 inPosition;
layout (location = 1) in vec3 inNormal;
layout (location = 2) in vec2 inUV;
layout (location = 3) flat in int inDrawID;

#include "modules/common_inputs.glsl"
#include "modules/shading.glsl"

layout (binding = 3) buffer Lights {
	PointLight lights[];
};

#define MATERIAL_INPUTS_BINDING_SET 1
#include "modules/material_inputs.glsl"

void main()
{
	vec4 normal = vec4(normalize(inNormal), 0);
	vec4 pos = vec4(inPosition, 1);
	vec3 eye = normalize((vp.view * pos).xyz);

	//uvs are flipped on y
	vec2 uv = inUV;
	uv.y = 1.f - uv.y;
	PBRMaterial mat = get_pbr_material(uv, inDrawID);

	vec3 shading = vec3(0);
	for (int i = 0; i < commonState.numLights; ++i) {
		PointLight light = lights[i];
		light.pos = vp.view * light.pos;
		Light std_light = standard_light(light, inPosition);
		shading += compute_shading(mat, std_light, normal.xyz, eye) /
		           (std_light.dir.w, std_light.dir.w);
	}

	outcolor = vec4(pow(shading, vec3(1.f/2.2f)), 1);
}
