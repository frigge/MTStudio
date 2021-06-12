#version 450
#extension GL_ARB_separate_shader_objects : enable

layout (location = 0) out vec4 outcolor;

layout (location = 0) in vec3 inPosition;
layout (location = 1) in vec3 inNormal;
layout (location = 2) in vec3 inTangent;
layout (location = 3) in vec2 inUV;
layout (location = 4) flat in int inDrawID;

#include "modules/common_inputs.glsl"

#define MATERIAL_INPUTS_BINDING_SET 1
#include "modules/material_inputs.glsl"
#include "modules/materials.glsl"

#include "modules/shading.glsl"

layout (binding = 3) buffer Lights {
	PointLight lights[];
};
#define BASE_OFFSET 4

//TODO reflections
#ifdef SKY
#define SKY_OFFSET 1
layout(binding = BASE_OFFSET) uniform sampler2D sky;
#else
#define SKY_OFFSET 0
#endif

//TODO shadows
#ifdef SHADOWS
#define MAX_LIGHTS 16
#define OFFSET BASE_OFFSET + SKY_OFFSET
layout(binding = OFFSET) uniform sampler2DShadow shadowmap;

struct ViewProjection_t
{
	mat4 view;
	mat4 proj;
};

layout(binding = OFFSET + 1) uniform ShadowVP {
	ViewProjection_t shadow_vp;
};
#endif

void main()
{
	mat4 normalMat = transpose(inverse(vp.view));
	vec3 normal  = normalize(inNormal);
	vec3 tangent = normalize(inTangent);
	mat3 tSpace  = get_tangent_space(tangent, normal.xyz);

	vec4 pos = vp.view * vec4(inPosition, 1);
	#ifdef PBR
	vec3 eye = normalize(pos.xyz);
	#endif

	//uvs are flipped on y
	vec2 uv = inUV;
	uv.y = 1.f - uv.y;
	PBRMaterial mat = get_pbr_material(uv, inDrawID);
	vec3 ntx = texture(textures[textureIdx[inDrawID].normal], uv).yxz;
	ntx = normalize(ntx * 2.f - 1.f)* -1.f;

	float normal_map_strength = 1.0f;
	normal = normalize(mix(normal, tSpace * ntx, normal_map_strength));
	normal = (normalMat * vec4(normal, 0)).xyz;

	vec3 shading = vec3(0);
	for (int i = 0; i < commonState.numLights; ++i) {
		PointLight light = lights[i];
		vec3 ligt_world_space_pos = light.pos.xyz;
		light.pos.xyz    = vec4(vp.view * vec4(light.pos.xyz, 1)).xyz;
		Light std_light  = standard_light(light, pos.xyz);
#ifdef PBR
		vec3 contribution = compute_shading(mat, std_light, normal.xyz, eye);
#else
		vec3 contribution = vec3(max(0, dot(-std_light.dir.xyz, normal.xyz))) * std_light.color;
#endif
		contribution /= std_light.dir.w * std_light.dir.w;

#ifdef SHADOWS
		float angle = light.pos.w * PI;
		mat4 lightTrans = inverse(shadow_vp.view);
		contribution *= 1.f - smoothstep(
		    angle - 0.01f,
		    angle + 0.01f,
		    acos(dot((normalMat * -lightTrans[2]).xyz, std_light.dir.xyz)));
		// contribution *= 1.f;

		vec4 lightp = shadow_vp.proj * shadow_vp.view * vec4(inPosition, 1);
		lightp.xyz /= lightp.w;
		lightp.xy = (lightp.xy + vec2(1)) * 0.5f;

		float is_visible = 1.f;
		if (lightp.w > 0) {
			is_visible = texture(shadowmap, lightp.xyz - vec3(0, 0, .0001f)).r;
		}
		contribution *= is_visible;
#endif
		shading += contribution;
	}

	outcolor = vec4(pow(shading, vec3(1.f / 2.2f)), 1);
	// outcolor = vec4(normal, 1);
	// outcolor = vec4(normalize(inNormal), 1);
}
