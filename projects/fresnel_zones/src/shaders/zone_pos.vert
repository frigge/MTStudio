#version 460

layout(location = 0) in vec3 inPosition;
layout(location = 0) out int zone_index;

struct ZonePlate
{
	vec2  pos;
	float depth;
	float size;
};

struct ZoneSettings
{
	float min_depth;
	float max_depth;
	float wavelength;
	float plate_size;
};

layout (binding = 0) uniform Settings {
	ZoneSettings zones;
	int          num_segments;
}
settings;

layout (binding = 1) buffer ZonePlate_Buffer {
	ZonePlate plates[];
};

void main()
{
	zone_index = gl_InstanceIndex;
	ZonePlate plate = plates[zone_index];
	//TODO compute size based on total hologram size and distance
	float size = plate.size;
	gl_Position = vec4(inPosition * size + vec3(plate.pos, 0), 1);
}
