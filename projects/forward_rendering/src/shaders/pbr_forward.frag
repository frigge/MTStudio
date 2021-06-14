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

#ifdef SKY
layout(binding = BASE_OFFSET) uniform sampler2D sky;

vec3 lookup_envmap(vec3 dir, float roughness)
{
	vec2 skyUV;
	skyUV.s = (atan(dir.x, dir.z) + PI) / (2 * PI);
	skyUV.t = max(0.f, min(1.f, acos(dir.y) / PI));
	skyUV.t = 1.f - skyUV.t;
	// return pow(texture(sky, skyUV).rgb, vec3(2.2));
	return texture(sky, skyUV, roughness * 12.f).rgb;
	return vec3(0);
}
#define SKY_OFFSET 1
#else
#define SKY_OFFSET 0
#endif

#ifdef SHADOWS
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
	vec3 eye = normalize(pos.xyz);

	//uvs are flipped on y
	vec2 uv = inUV;
	uv.y = 1.f - uv.y;
	vec3 ntx = texture(textures[textureIdx[inDrawID].normal], uv).yxz;
	ntx = normalize(ntx * 2.f - 1.f)* -1.f;

	float normal_map_strength = 1.0f;
	normal = normalize(mix(normal, tSpace * ntx, normal_map_strength));
	normal = (normalMat * vec4(normal, 0)).xyz;

	PBRMaterial mat = get_pbr_material(uv, inDrawID);
	vec3 env = vec3(0);
#ifdef SKY
	env = lookup_envmap(reflect(normal, eye), mat.roughness);
	mat.specular *= env;
	env *= 0.02f;
#endif


	vec3 shading = env;
	vec3 total_light = vec3(0);
	for (int i = 0; i < commonState.numLights; ++i) {
		PointLight light = lights[i];
		vec3 ligt_world_space_pos = light.pos.xyz;
		light.pos.xyz    = vec4(vp.view * vec4(light.pos.xyz, 1)).xyz;
		Light std_light  = standard_light(light, pos.xyz);
		float spot_cutoff = 1.f;
#ifdef PBR
		vec3 contribution = compute_shading(mat, std_light, normal.xyz, eye);
#else
		vec3 contribution = vec3(max(0, dot(-std_light.dir.xyz, normal.xyz)));
#endif
		float falloff = 1.f / (std_light.dir.w * std_light.dir.w);

		float is_visible = 1.f;
#ifdef SHADOWS
		float angle = light.pos.w * PI;
		mat4 lightTrans = inverse(shadow_vp.view);
		spot_cutoff =
		    1.f - smoothstep(angle - 0.01f,
		                     angle + 0.01f,
		                     acos(dot((normalMat * -lightTrans[2]).xyz,
		                              std_light.dir.xyz)));

		vec4 lightp = shadow_vp.proj * shadow_vp.view * vec4(inPosition, 1);
		lightp.xyz /= lightp.w;
		lightp.xy = (lightp.xy + vec2(1)) * 0.5f;

		if (lightp.w > 0) {
			is_visible = texture(shadowmap, lightp.xyz - vec3(0, 0, .0001f)).r;
		}
		else {
			is_visible = 0.f;
		}
#endif
		vec3 lighting = vec3(is_visible * falloff * spot_cutoff);
		total_light += is_visible * spot_cutoff * falloff;
		contribution *= lighting;
		shading += contribution;
	}

#ifdef SKY
#ifdef PBR
	vec3 v    = -eye;
	vec3 h    = normal;
	vec3 fres = fresnel(h, v, vec3(mat.specular));
#else
	vec3 fres = vec3(mat.specular);
#endif
#endif
	outcolor = vec4(pow(shading, vec3(1.f / 2.2f)), 1);
	// outcolor = vec4(normal, 1);
	// outcolor = vec4(normalize(inNormal), 1);
}
