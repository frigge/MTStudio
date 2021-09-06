#pragma once

#include <cstdint>
struct ZoneSettings
{
	float min_depth = .1f;
	float max_depth = 1.f;
};

struct ZoneInterface
{
	uint32_t lut_queue = ~0u;
	bool     dirty     = true;
};
