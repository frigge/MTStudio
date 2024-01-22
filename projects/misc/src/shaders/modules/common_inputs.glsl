#ifndef COMMON_INPUTS
#define COMMON_INPUTS

#ifndef COMMON_INPUTS_BINDING_SET
#define COMMON_INPUTS_BINDING_SET 0
#endif

layout(set = COMMON_INPUTS_BINDING_SET, binding = 0) uniform ViewProjection
{
	mat4 view;
	mat4 proj;
	float near;
	float far;
    float focal_plane;
    float aperture_size;
} vp;

layout(set = COMMON_INPUTS_BINDING_SET, binding = 1) uniform CommonState
{
	ivec2 size;
	uint  s;
	uint  numLights;
	uint  numAreaLights;
	uint  current_selection;
	uint  object_under_mouse;
}
commonState;

#endif // COMMON_INPUTS
