#pragma once

struct alignas(16) Aperture
{
	glm::mat4 trans{1};
	float     width{10.f};
	float     height{10.f};
	float     importance_sampling{1.f};
};

struct ApertureInterface
{
	bool dirty{false};
};

struct ApertureSettings
{
	Aperture gpu_aperture_settings;
	bool symmetric_aperture{true};
};
