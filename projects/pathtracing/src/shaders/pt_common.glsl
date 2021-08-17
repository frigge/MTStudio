#ifndef PT_COMMON
#define PT_COMMON

#ifndef PT_COMMON_BINDING_SET
#define PT_COMMON_BINDING_SET 0
#endif

layout(set = PT_COMMON_BINDING_SET, binding = 0, rgba32f)  uniform image2D throughput_brdf_image;
layout(set = PT_COMMON_BINDING_SET, binding = 1, rgba32f)  uniform image2D throughput_light_image;
layout(set = PT_COMMON_BINDING_SET, binding = 2, r32f)     uniform image2D probability_brdf_image;
layout(set = PT_COMMON_BINDING_SET, binding = 3, r32f)     uniform image2D probability_light_image;
layout(set = PT_COMMON_BINDING_SET, binding = 4, r8_snorm) uniform uimage2D path_length_image;

layout(set = PT_COMMON_BINDING_SET, binding = 5) buffer Settings {
	uint max_length;
};

#include "modules/random.glsl"

uint ptSeed(ivec2 size, float path_length, uint offset) {
	return computeSeed(commonState.s, 10 * max_length, size) + 10 * uint(path_length) + offset;
}

#endif
