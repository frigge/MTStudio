#version 450
#extension GL_ARB_separate_shader_objects : enable

layout (location = 0) out vec4 outPosition;
layout (location = 1) out vec4 outNormal;
layout (location = 2) out vec4 outTangent;
layout (location = 3) out vec4 outUV;
layout (location = 4) out uint objectidx;

layout (location = 0) in vec4 inPosition;
layout (location = 1) in vec4 inNormal;
layout (location = 2) in vec4 inTangent;
layout (location = 3) in vec2 inUV;
layout (location = 4) flat in int inDrawID;

#define FRAGMENT
#include "modules/random.glsl"

#include "modules/common_inputs.glsl"

#define MATERIAL_INPUTS_BINDING_SET 1
#include "modules/material_inputs.glsl"

void main() {
	TextureIdx txIdx = textureIdx[inDrawID];
	vec4 albedo = vec4(1);
	if (txIdx.albedo < ~0u) {
		albedo = texture(textures[txIdx.albedo], inUV);
	}
	if (albedo.a <
	    randFloat(wang_hash(commonState.s) + wang_hash(uint(gl_FragCoord.x)) +
	              wang_hash(uint(gl_FragCoord.y)))) {
		discard;
	}

	outPosition = vec4(inPosition.xyz, 1.0);
	outNormal   = vec4(normalize(inNormal.xyz), 1.0);
	outTangent  = vec4(normalize(inTangent.xyz), 1.0);
	objectidx   = inDrawID + 1;
	outUV       = vec4(inUV, vec2(1));
}
