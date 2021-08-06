#version 460

layout (location = 0) in vec3 inPosition;
layout (location = 0) out vec3 outPosition;

#ifndef POS_ONLY
layout (location = 1) in vec3 inNormal;
layout (location = 1) out vec3 outNormal;
#endif

#define VERTEX
#include "modules/common_inputs.glsl"

#ifdef JITTERED
#include "modules/random.glsl"
#endif

layout (binding = 2) buffer Transformation {
	mat4 trans[];
};

#ifdef USE_METAL
layout(push_constant) uniform DrawID { int drawID; };
#else
#define drawID gl_DrawID
#endif

void main()
{
	mat4 model = trans[drawID];
	outPosition = (model * vec4(inPosition, 1)).xyz;
	vec4 pos = vp.proj * vp.view * vec4(outPosition, 1);

	vec2 jitter = vec2(0);
#ifdef JITTERED
	jitter =
	    (vec2(haltonFloat(0, commonState.s), haltonFloat(1, commonState.s)) -
	     vec2(0.5)) *
	    pos.w / vec2(commonState.size);
	jitter *= 3.f;
#endif

	vec4 finalPosition = pos + vec4(jitter, vec2(0));

#ifndef POS_ONLY
	outNormal = (transpose(inverse(model)) * vec4(inNormal, 0)).xyz;
#endif
	gl_Position = finalPosition;
}
