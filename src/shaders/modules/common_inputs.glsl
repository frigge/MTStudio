#ifndef COMMON_INPUTS
#define COMMON_INPUTS

#ifndef COMMON_INPUTS_BINDING_OFFSET
#define COMMON_INPUTS_BINDING_OFFSET 0
#endif

layout(binding = COMMON_INPUTS_BINDING_OFFSET) uniform ViewProjection
{
	mat4 view;
	mat4 proj;
} vp;

layout(binding = COMMON_INPUTS_BINDING_OFFSET + 1) uniform CommonState
{
	ivec2 size;
	uint  s;
	uint  numLights;
	uint  current_selection;
	uint  object_under_mouse;
}
commonState;

#endif // COMMON_INPUTS
