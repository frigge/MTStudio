module common_inputs;

public struct ViewProjection
{
	float4x4 view;
	float4x4 proj;
	float    near;
	float    far;
	float    focal_plane;
	float    aperture_size;
};

public struct CommonState
{
	int2 size;
	uint s;
	uint numLights;
	uint numAreaLights;
	uint current_selection;
	uint object_under_mouse;
};
