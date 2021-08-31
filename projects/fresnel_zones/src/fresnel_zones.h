#pragma once

#include <cstdint>
struct ZoneSettings
{
	float min_depth = .1f;
	float max_depth = .1f;
	float min_size  = .1f;
	float max_size  = .1f;
};

struct ZoneInterface
{
	uint32_t lut_queue = ~0u;
	bool     dirty     = true;
};
