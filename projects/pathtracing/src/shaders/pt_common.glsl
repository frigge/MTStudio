#ifndef PT_SETTINGS
#define PT_SETTINGS

#ifndef PT_SETTINGS_OFSET
#define PT_SETTINGS_OFSET 0
#endif

#ifndef COMMON_INPUTS_BINDING_SET
#define COMMON_INPUTS_BINDING_SET 1
#endif
#include "modules/common_inputs.glsl"

#include "modules/random.glsl"

layout(binding = PT_SETTINGS_OFSET) buffer Settings {
	uint path_length;
	uint max_length;
};

uint ptSeed(ivec2 size, uint offset) {
	return computeSeed(commonState.s, 10 * max_length, size) + 10 * path_length + offset;
}

#endif
