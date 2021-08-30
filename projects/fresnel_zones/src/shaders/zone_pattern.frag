#version 460

#define FRAGMENT
#include "modules/wave_optics.glsl"

layout(location = 0) flat in int zone_index;
layout(location = 0) out vec4 wavefront;

layout (binding = 0) uniform Settings {
	float min_depth;
	float max_depth;
	int   num_segments;
}
settings;

struct ZonePlate
{
	vec2  pos;
	float depth;
};

layout (binding = 1) buffer ZonePlate_Buffer {
	ZonePlate plates[];
};

layout(binding = 2) uniform sampler2D lookup_table;

layout (set = 1, binding = 0) buffer Apertures {
	Aperture aperture;
};

void main()
{
	ZonePlate plate = plates[zone_index];

	vec2 res = vec2(1024, 1024);
	float size = 1.f;
	vec2 d =  (gl_FragCoord.xy / res) * 2.f - 1.f - plate.pos;
	//i forgot how this works :( i wrote it myself.
	//so lets reason about it step by step ...
	//d is the plate relative position, where
	vec2 uv = vec2(length(d) * 0.707106,
	               (plate.depth - settings.min_depth) /
	                   (settings.max_depth - settings.min_depth));
	// wavefront = vec4(1, 0, 1, 1);
	float w   = 1.f / settings.num_segments;
	wavefront = vec4(texture(lookup_table, uv).rg * w, 0, 1);
}
