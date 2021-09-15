#version 460

#define FRAGMENT
#include "modules/wave_optics.glsl"

layout(location = 0) flat in int zone_index;
layout(location = 0) out vec2 wavefront;

layout (binding = 0) uniform Settings {
	float min_depth;
	float max_depth;
}
settings;

layout (binding = 1) buffer Pos_Buffer {
	vec2 pos[];
};

layout (binding = 3) buffer Weight_Buffer {
	float weight[];
};

layout(binding = 4) uniform sampler2D lookup_table;

layout (set = 1, binding = 0) buffer Apertures {
	Aperture aperture;
};

#define GBUFFER_BINDING_SET 2
#include "modules/gbuffer.glsl"

void main()
{
	vec2  res  = vec2(1024, 1024);
	float size = 1.f;
	vec2  uv   = gl_FragCoord.xy / res;

	float w = weight[zone_index];

	vec2 value = vec2(0);

	int iter = 1;
	#pragma unroll
	for (int i = 0; i < iter; ++i) {
	// {

		vec2 jitter = (randFloat2(uvec2(i, wang_hash(i))) * 2.f - 1.f);
		vec2  p = pos[zone_index] + jitter * 0.01;

		vec2 d = uv - p;
		float depth = max(settings.min_depth,
		                  min(settings.max_depth, texture(positionTx, p).z));

		vec2 lut_uv = vec2(length(d),
		                   (depth - settings.min_depth) /
		                       (settings.max_depth - settings.min_depth));

		value += texture(lookup_table, lut_uv).rg;
		// value += lut_uv;
	}
	value /= iter;
	// float threshold = 1;
	// if (dot(value, value) < threshold) discard;
	wavefront = value * w * 0.01;
}
