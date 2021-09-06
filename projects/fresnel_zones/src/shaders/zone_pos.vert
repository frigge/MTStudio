#version 460

layout(location = 0) in vec3 inPosition;
layout(location = 0) out int zone_index;

layout (binding = 1) buffer Pos_Buffer {
	vec2  plate_positions[];
};
layout (binding = 2) buffer Size_Buffer {
	float plate_sizes[];
};

void main()
{
	zone_index = gl_InstanceIndex;
	vec2  pos   = plate_positions[zone_index];
	float size  = plate_sizes[zone_index];
	gl_Position = vec4(inPosition * size + vec3(pos * 2.f - 1.f, 0), 1);
}
