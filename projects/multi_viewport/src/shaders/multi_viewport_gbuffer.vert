#version 450
#extension GL_ARB_shader_draw_parameters : enable

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec3 inTangent;
layout(location = 3) in vec2 inUVs;

layout(location = 0) out vec4 outPosition;
layout(location = 1) out vec4 outNormal;
layout(location = 2) out vec4 outTangent;
layout(location = 3) out vec2 outUVs;
layout(location = 4) out int  outDrawID;

#include "modules/common_inputs.glsl"

struct Viewport {
	mat4 view;
	mat4 proj;
};
layout(set = 1, binding = 0) buffer Viewports {
	ivec2 numSplits;
	Viewport viewports[];
};

// Viewport target for this pass
layout(push_constant) uniform TargetViewport {
	uint viewportIdx;
};

//this is the contents of the transformation buffer we filled last time
layout (set = 1, binding = 1) buffer Transformation {
	mat4 trans[];
};

//@EXERCISE_FN 04
void main()
{
	outDrawID   = gl_DrawIDARB;

	//TODO remember vkDrawIndexedIndirect? turns out, the benefit of
	//it is, that we get a variable here, called "gl_DrawIDARB" that
	//contains the index of the currently drawn object. This is
	//convenient for us since trans contains all model matrices for
	//all objects. Retrieve the corresponding model matrix for the current object.
	//@EXERCISE
	mat4 model = trans[gl_DrawIDARB];
	//<==

	// TODO get the model and view transformation from the vp variable
	// (see modules/common_inputs.glsl).
	//@EXERCISE
	mat4 viewproj = viewports[viewportIdx].proj * viewports[viewportIdx].view;
	//<==


	// TODO transform "inPosition" to world space and store the result in "outPosition"
	// @EXERCISE
	outPosition = model * vec4(inPosition, 1);
	//<==

	//TODO transform the outPosition using the view and projection
	//matrix to NDC space and store the result in "gl_Position"
	// @EXERCISE
	gl_Position = viewproj * outPosition;
	//<==

	//TODO transform the "inNormal" to world space and store the
	//result in "outNormal". Remember how to handle normals from one
	//of the previous lectures.
	//@EXERCISE
	outNormal  = inverse(transpose(model)) * vec4(inNormal, 0);
	outTangent = inverse(transpose(model)) * vec4(inTangent, 0);
	//<==

	vec2 uv     = vec2(inUVs.x, 1.f - inUVs.y);
	outUVs      = uv;
}
