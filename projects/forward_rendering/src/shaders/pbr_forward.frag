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

#ifdef SKY
layout(binding = 4) uniform sampler2D sky;

vec3 lookup_envmap(vec3 dir, float roughness)
{
	vec2 skyUV;
	skyUV.s = (atan(dir.x, dir.z) + PI) / (2 * PI);
	skyUV.t = max(0.f, min(1.f, acos(dir.y) / PI));
	return pow(textureLod(sky, skyUV, roughness * 12.f).rgb, vec3(2.2f));
}
#endif

#ifdef SHADOWS
layout(set = 2, binding = 0) uniform sampler2DShadow shadowmap;

struct ViewProjection_t
{
	mat4 view;
	mat4 proj;
};

layout(set = 2, binding = 1) uniform ShadowVP {
	ViewProjection_t shadow_vp;
};
#endif

void main()
{
	mat4 normalMat = transpose(inverse(vp.view));
	mat4 invView = inverse(normalMat);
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
	normal = tSpace * ntx;
	normal = (normalMat * vec4(normal, 0)).xyz;

	PBRMaterial mat = get_pbr_material(uv, inDrawID);
	if (mat.albedo.a < 0.5f) discard;
	vec3 specular_env = vec3(0);
	vec3 diffuse_env = vec3(0);
#ifdef SKY
	vec3 world_normal = (invView * vec4(normal, 0)).xyz;
	vec3 world_eye = (invView * vec4(eye, 0)).xyz;
	specular_env =
	    lookup_envmap(reflect(world_eye, world_normal), mat.roughness);
	diffuse_env = lookup_envmap(reflect(world_eye, world_normal), 1.f);
#endif


	// vec3 shading = env;
	vec3 shading = vec3(0);
	for (int i = 0; i < commonState.numLights; ++i) {
		float      is_visible  = 1.f;
		float      spot_cutoff = 1.f;
		PointLight light       = lights[i];
		light.pos.xyz          = vec4(vp.view * vec4(light.pos.xyz, 1)).xyz;
		Light std_light        = standard_light(light, pos.xyz);

#ifdef SHADOWS
		float angle      = light.pos.w * PI;
		mat4  lightTrans = inverse(shadow_vp.view);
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
		} else {
			is_visible = 0.f;
		}
#endif
		float falloff = 1.f / (std_light.dir.w * std_light.dir.w);

#ifdef PBR
		vec3 contribution = compute_shading(mat, std_light, normal.xyz, eye);
#else
		vec3 contribution = vec3(max(0, dot(-std_light.dir.xyz, normal.xyz)));
#endif
		contribution *= is_visible * falloff * spot_cutoff;
		shading += contribution;
	}

#ifdef SKY
#ifdef PBR
	// specular_env = vec3(0);
	// diffuse_env = vec3(0);
	vec3 dielectric_fres    = fresnel(normal, -eye, vec3(mat.specular));
	vec3 dielectric_shading =
	    (1.f - dielectric_fres) * mat.albedo.rgb * diffuse_env +
	    dielectric_fres * specular_env;
	vec3 electric_fres    = fresnel(normal, -eye, mat.albedo.rgb);
	vec3 electric_shading = electric_fres * specular_env;
	shading += mix(dielectric_shading, electric_shading, mat.metalness) * 0.2f;
#else
	shading += diffuse_env * mat.albedo.rgb;
#endif
#endif
	// shading = max(vec3(0.0f), shading - vec3(0.004f));
	// shading = (shading * (6.2f * shading + vec3(0.5f))) /
	//         (shading * (6.2f * shading + vec3(1.7f)) + vec3(0.06f));
	shading = 1.f - exp(-shading);

	outcolor = vec4(pow(shading, vec3(1.f / 2.2f)), 1);
	// outcolor = vec4(env, 1);
	// outcolor = vec4((invView * vec4(normal, 0)).xyz, 1);
}
