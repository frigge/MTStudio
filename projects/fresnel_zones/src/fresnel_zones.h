#pragma once

#include <cstdint>
struct ZoneSettings
{
	float min_depth  = .65f;
	float max_depth  = .65f;
	float wavelength = .65f;
	float plate_size = .65f;
};

struct ZoneInterface
{
	uint32_t lut_queue = ~0u;
	bool     lut_dirty = true;
};
