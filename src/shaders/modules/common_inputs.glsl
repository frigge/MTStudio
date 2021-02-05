#ifndef COMMON_INPUTS
#define COMMON_INPUTS

layout(set = 0, binding = 0) uniform ViewProjection
{
	mat4 view;
	mat4 proj;
} vp;

layout(set = 0, binding = 1) uniform CommonState
{
	ivec2 size;
	uint  s;
	uint  numLights;
	uint  current_selection;
	uint  object_under_mouse;
}
commonState;

#endif // COMMON_INPUTS
