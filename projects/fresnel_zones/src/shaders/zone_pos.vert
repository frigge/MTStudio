#version 460

layout(location = 0) in vec3 inPosition;
struct ZonePlate
{
	vec2  pos;
	float depth;
	float size;
};

layout (binding = 0) buffer ZonePlate_Buffer {
	ZonePlate plates;
};

layout (binding = 1) uniform Settings {
	float wavelength;
} settings;

void main()
{
	gl_Position = vec4(inPosition, 1);
}
